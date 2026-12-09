; ============================================================================
; src\tet_code.inc - Tetris Game Code (Prefix: TET_)
; ============================================================================
; Roles (Branch: tetris):
;   - Jhondel Presbitero: Core Logic (TET_InitState, TET_GetMask,
;                         TET_CanPlace, TET_LockPiece, TET_ClearLines,
;                         TET_SpawnPiece)
;   - Vinz Tan:           UI/Controls & QA (arena/HUD drawing, controls, loop)
;
; Contract:
;   - Entry point: TET_Play
;   - Must reset all TET_* game state on every call (replay-safe).
;   - Must support ESC to quit cleanly.
;   - Must preserve all modified registers EXCEPT AX.
;   - Must return final unsigned 16-bit score in AX.
;   - Helper procedures are defined before callers for 1-pass TASM safety.
; ============================================================================

; ============================================================================
; JHONDEL: CORE LOGIC PROCEDURES
; ============================================================================

; ----------------------------------------------------------------------------
; TET_InitState
;   Resets all TET_* game state variables and clears the 200-byte TET_Board.
;   Seeds TET_NextType with a random piece (0..6). Must be called at the
;   start of TET_Play so replays always start clean.
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_InitState PROC
    PUSH AX
    PUSH CX
    PUSH DI

    ; Zero the 200-byte 10x20 playfield board
    MOV DI, OFFSET TET_Board
    MOV CX, TET_BOARD_SIZE
TET_IS_ClearLoop:
    MOV BYTE PTR [DI], 0
    INC DI
    LOOP TET_IS_ClearLoop

    ; Reset active piece, score, lines, level, gravity, and game-over flag
    MOV TET_CurType, 0
    MOV TET_CurRot, 0
    MOV TET_CurX, TET_SPAWN_X
    MOV TET_CurY, TET_SPAWN_Y
    MOV TET_Score, 0
    MOV TET_Lines, 0
    MOV TET_Level, 1
    MOV TET_GameOver, 0
    MOV TET_GravTick, 0
    MOV TET_GravDelay, 10

    ; Pre-roll upcoming piece (0..6) for TET_SpawnPiece and HUD preview
    MOV AX, TET_NUM_PIECES
    CALL ENG_RandRange
    MOV TET_NextType, AL

    POP DI
    POP CX
    POP AX
    RET
TET_InitState ENDP

; ----------------------------------------------------------------------------
; TET_GetMask
;   Looks up the 16-bit 4x4 bitmask for a piece type and rotation.
;   Input:  AL = piece type (0..6)
;           AH = rotation (0..3; masked safely with AND 03h)
;   Output: AX = 16-bit bitmask from TET_Shapes
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_GetMask PROC
    PUSH BX
    PUSH SI

    ; Extract rotation (0..3) into BX
    MOV BL, AH
    AND BL, 03h
    XOR BH, BH

    ; Compute byte offset: SI = (type * 4 + rot) * 2
    XOR AH, AH
    SHL AX, 1                   ; AX = type * 2
    SHL AX, 1                   ; AX = type * 4
    ADD AX, BX                  ; AX = type * 4 + rot (word index 0..27)
    SHL AX, 1                   ; AX = byte offset (0..54)
    MOV SI, AX

    MOV BX, OFFSET TET_Shapes
    MOV AX, [BX+SI]             ; Load 16-bit 4x4 piece bitmask

    POP SI
    POP BX
    RET
TET_GetMask ENDP

; ----------------------------------------------------------------------------
; TET_CanPlace
;   Checks if a piece (type, rot) can be placed at signed board coords (X, Y)
;   without hitting the walls (X < 0 or X >= 10), floor (Y >= 20), or any
;   non-zero locked cell in TET_Board. Cells above the top (Y < 0) are
;   allowed as long as their X coordinate stays within 0..9.
;   Input:  AL = piece type (0..6)
;           AH = rotation (0..3)
;           DL = candidate board X (signed byte)
;           DH = candidate board Y (signed byte)
;   Output: AX = 1 if valid placement, AX = 0 if blocked / collision
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_CanPlace PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI
    PUSH DI

    ; Fetch 16-bit 4x4 bitmask into BX (MSB = row 0 col 0)
    CALL TET_GetMask
    MOV BX, AX

    XOR CH, CH                  ; CH = local row r (0..3)
TET_CP_RowLoop:
    XOR CL, CL                  ; CL = local col c (0..3)
TET_CP_ColLoop:
    SHL BX, 1                   ; Shift MSB into Carry Flag
    JNC TET_CP_NextCol          ; Bit = 0 -> empty cell in 4x4 grid

    ; Check horizontal bounds: col = DL + CL must be in [0, 9]
    MOV AL, DL
    ADD AL, CL                  ; AL = signed board col
    CMP AL, 0
    JL TET_CP_Blocked           ; Hit left wall
    CMP AL, TET_BOARD_W
    JGE TET_CP_Blocked          ; Hit right wall

    ; Check vertical bounds: row = DH + CH must be < 20
    MOV AH, DH
    ADD AH, CH                  ; AH = signed board row
    CMP AH, TET_BOARD_H
    JGE TET_CP_Blocked          ; Hit floor
    CMP AH, 0
    JL TET_CP_NextCol           ; Above top edge: legal, no board cell

    ; Board collision check: TET_Board[row * 10 + col] == 0
    MOV DI, AX
    AND DI, 00FFh               ; DI = col (0..9)
    MOV AL, AH
    XOR AH, AH                  ; AX = row (0..19)
    SHL AX, 1                   ; AX = row * 2
    MOV SI, AX                  ; SI = row * 2
    SHL AX, 1                   ; AX = row * 4
    SHL AX, 1                   ; AX = row * 8
    ADD SI, AX                  ; SI = row * 10
    ADD SI, DI                  ; SI = row * 10 + col (0..199)
    ADD SI, OFFSET TET_Board
    CMP BYTE PTR [SI], 0
    JNE TET_CP_Blocked          ; Overlaps an existing locked block

TET_CP_NextCol:
    INC CL
    CMP CL, 4
    JB TET_CP_ColLoop

    INC CH
    CMP CH, 4
    JB TET_CP_RowLoop

    MOV AX, 1                   ; All 4 cells valid
    JMP TET_CP_Done

TET_CP_Blocked:
    XOR AX, AX                  ; Collision detected

TET_CP_Done:
    POP DI
    POP SI
    POP DX
    POP CX
    POP BX
    RET
TET_CanPlace ENDP

; ============================================================================
; VINZ: UI / CONTROLS & GAME ENTRY POINT (Starter Stub - Core Hooked In)
; ============================================================================

TET_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Reset all TET_* game state and 10x20 board on every call
    CALL TET_InitState

    ; 2. Draw starter arena screen
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, ENG_COL_MAG
    CALL ENG_DrawBox

    MOV DL, 24
    MOV DH, 4
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET TET_Title
    CALL ENG_DrawText

    MOV DL, 28
    MOV DH, 8
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET TET_Msg1
    CALL ENG_DrawText

    MOV DL, 22
    MOV DH, 11
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET TET_Msg2
    CALL ENG_DrawText

    MOV DL, 19
    MOV DH, 13
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET TET_Msg3
    CALL ENG_DrawText

    MOV DL, 33
    MOV DH, 17
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET TET_ScoreLbl
    CALL ENG_DrawText

    MOV AX, TET_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    CALL ENG_FlushKeys

    ; 3. Non-blocking game loop (replace with piece gravity/input/line clear)
TET_Loop:
    CALL ENG_GetKey
    CMP AX, 0
    JE TET_Tick

    CMP AL, ENG_KEY_ESC
    JE TET_Done

    CMP AL, ENG_KEY_SPACE
    JNE TET_Tick

    ADD TET_Score, 10
    MOV AX, TET_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    MOV AX, 1200
    MOV CX, 30
    CALL ENG_Beep

TET_Tick:
    MOV AX, 50                  ; ~20 FPS pacing
    CALL ENG_Delay
    JMP TET_Loop

TET_Done:
    MOV AX, TET_Score           ; Return final score in AX

    POP SI
    POP DX
    POP CX
    POP BX
    RET
TET_Play ENDP

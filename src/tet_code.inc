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

; ----------------------------------------------------------------------------
; TET_LockPiece
;   Stamps the active piece (TET_CurType, TET_CurRot, TET_CurX, TET_CurY)
;   into TET_Board with value (TET_CurType + 1) in [1..7].
;   Safely ignores any cell outside [0..9] x [0..19] to prevent corruption.
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_LockPiece PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI
    PUSH DI

    ; Load active piece 16-bit bitmask into BX
    MOV AL, TET_CurType
    MOV AH, TET_CurRot
    CALL TET_GetMask
    MOV BX, AX

    MOV DL, TET_CurX            ; DL = signed piece X
    MOV DH, TET_CurY            ; DH = signed piece Y

    XOR CH, CH                  ; CH = local row r (0..3)
TET_LP_RowLoop:
    XOR CL, CL                  ; CL = local col c (0..3)
TET_LP_ColLoop:
    SHL BX, 1                   ; Shift MSB into Carry Flag
    JNC TET_LP_NextCol          ; Bit = 0 -> skip

    ; Compute board col = DL + CL and check 0 <= col < 10
    MOV AL, DL
    ADD AL, CL
    CMP AL, 0
    JL TET_LP_NextCol
    CMP AL, TET_BOARD_W
    JGE TET_LP_NextCol

    ; Compute board row = DH + CH and check 0 <= row < 20
    MOV AH, DH
    ADD AH, CH
    CMP AH, 0
    JL TET_LP_NextCol
    CMP AH, TET_BOARD_H
    JGE TET_LP_NextCol

    ; Compute SI = OFFSET TET_Board + row * 10 + col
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

    ; Store piece ID = TET_CurType + 1 (1..7)
    MOV AL, TET_CurType
    INC AL
    MOV BYTE PTR [SI], AL

TET_LP_NextCol:
    INC CL
    CMP CL, 4
    JB TET_LP_ColLoop

    INC CH
    CMP CH, 4
    JB TET_LP_RowLoop

    POP DI
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
TET_LockPiece ENDP

; ----------------------------------------------------------------------------
; TET_ClearLines
;   Scans TET_Board top-to-bottom (rows 0..19) for completed 10-cell rows.
;   For each full row, shifts all rows above it down by 1 row and clears
;   row 0 to zeros. Updates TET_Lines, TET_Score (via TET_LineScores),
;   TET_Level (1..9), and TET_GravDelay (10..2).
;   Output: AX = number of lines cleared in this call (0..4)
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_ClearLines PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI
    PUSH DI

    XOR BX, BX                  ; BH = current row (0..19), BL = cleared count
    XOR DX, DX                  ; DX = row byte offset (row * 10)

TET_CL_RowLoop:
    ; Check if all 10 cells in row BH are non-zero
    MOV SI, OFFSET TET_Board
    ADD SI, DX
    MOV CX, TET_BOARD_W
TET_CL_CheckCol:
    CMP BYTE PTR [SI], 0
    JE TET_CL_NextRow           ; Empty cell found -> row not full
    INC SI
    LOOP TET_CL_CheckCol

    ; Full row found!
    INC BL

    ; Shift rows 0..(BH-1) down by 10 bytes (copy backwards to avoid overlap)
    CMP DX, 0
    JE TET_CL_ZeroTop

    MOV CX, DX                  ; Bytes to copy = row * 10
    MOV SI, OFFSET TET_Board
    ADD SI, DX
    DEC SI                      ; SI = &TET_Board[rowOff - 1]
    MOV DI, SI
    ADD DI, TET_BOARD_W         ; DI = &TET_Board[rowOff + 9]
TET_CL_ShiftLoop:
    MOV AL, BYTE PTR [SI]
    MOV BYTE PTR [DI], AL
    DEC SI
    DEC DI
    LOOP TET_CL_ShiftLoop

TET_CL_ZeroTop:
    ; Zero out top row (TET_Board[0..9])
    MOV DI, OFFSET TET_Board
    MOV CX, TET_BOARD_W
TET_CL_ZeroLoop:
    MOV BYTE PTR [DI], 0
    INC DI
    LOOP TET_CL_ZeroLoop

TET_CL_NextRow:
    ADD DX, TET_BOARD_W         ; Advance row offset by 10
    INC BH
    CMP BH, TET_BOARD_H
    JB TET_CL_RowLoop

    ; Move cleared count into DX for scoring & return value
    XOR DH, DH
    MOV DL, BL
    CMP DX, 0
    JE TET_CL_Return

    ; Update total cleared lines
    ADD TET_Lines, DX

    ; Add classic score bonus from TET_LineScores[min(DX, 4)]
    MOV SI, DX
    CMP SI, 4
    JBE TET_CL_IdxOk
    MOV SI, 4
TET_CL_IdxOk:
    SHL SI, 1                   ; Word offset (0, 2, 4, 6, 8)
    MOV BX, OFFSET TET_LineScores
    MOV AX, [BX+SI]
    ADD TET_Score, AX

    ; Update level = min(9, (TET_Lines / 10) + 1) and gravity delay
    PUSH DX                     ; Preserve cleared count across DIV
    MOV AX, TET_Lines
    XOR DX, DX
    MOV BX, 10
    DIV BX                      ; AX = TET_Lines / 10
    INC AX                      ; Level starts at 1
    CMP AX, 9
    JBE TET_CL_LvlOk
    MOV AX, 9
TET_CL_LvlOk:
    MOV TET_Level, AL

    ; GravDelay = max(2, 11 - Level)
    MOV BL, 11
    SUB BL, AL
    CMP BL, 2
    JAE TET_CL_DelOk
    MOV BL, 2
TET_CL_DelOk:
    MOV TET_GravDelay, BL
    POP DX                      ; Restore cleared count

TET_CL_Return:
    MOV AX, DX                  ; Return cleared lines count in AX

    POP DI
    POP SI
    POP DX
    POP CX
    POP BX
    RET
TET_ClearLines ENDP

; ----------------------------------------------------------------------------
; TET_SpawnPiece
;   Spawns the next tetromino at the top-center of the 10x20 board:
;     1. Moves TET_NextType -> TET_CurType
;     2. Rolls a fresh TET_NextType in 0..6 via ENG_RandRange
;     3. Resets TET_CurRot = 0, TET_CurX = TET_SPAWN_X (3),
;        TET_CurY = TET_SPAWN_Y (0), TET_GravTick = 0
;     4. Calls TET_CanPlace to detect top-out (Game Over)
;   Output: AX = 1 if piece spawned cleanly (TET_GameOver = 0)
;           AX = 0 if spawn position is blocked (TET_GameOver = 1)
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_SpawnPiece PROC
    PUSH DX

    ; Promote queued piece to active piece
    MOV AL, TET_NextType
    MOV TET_CurType, AL

    ; Roll next preview piece (0..6)
    MOV AX, TET_NUM_PIECES
    CALL ENG_RandRange
    MOV TET_NextType, AL

    ; Reset active piece transform & gravity tick
    MOV TET_CurRot, 0
    MOV TET_CurX, TET_SPAWN_X
    MOV TET_CurY, TET_SPAWN_Y
    MOV TET_GravTick, 0

    ; Check whether spawn location is free (top-out / Game Over check)
    MOV AL, TET_CurType
    MOV AH, TET_CurRot
    MOV DL, TET_CurX
    MOV DH, TET_CurY
    CALL TET_CanPlace           ; AX = 1 if free, 0 if blocked

    CMP AX, 0
    JE TET_SP_TopOut
    MOV TET_GameOver, 0
    JMP TET_SP_Done

TET_SP_TopOut:
    MOV TET_GameOver, 1

TET_SP_Done:
    POP DX
    RET
TET_SpawnPiece ENDP

; ============================================================================
; VINZ: UI / CONTROLS & GAME ENTRY POINT (Starter Stub - Core Ready)
; ============================================================================
; Core Logic API ready for Vinz's arena/HUD/controls loop:
;   1. Start of TET_Play: CALL TET_InitState  ->  CALL TET_SpawnPiece
;   2. Move / Rotate:     load AL=TET_CurType, AH=newRot, DL=newX, DH=newY
;                         CALL TET_CanPlace  (AX=1 -> apply new pos/rot)
;   3. On landing:        CALL TET_LockPiece -> CALL TET_ClearLines (AX=0..4)
;                         -> CALL TET_SpawnPiece (AX=0 -> Game Over, exit!)
;   4. Rendering helper:  load AL=type, AH=rot -> CALL TET_GetMask (AX=mask)
;                         piece color = TET_Colors[type]; board cell 1..7 ->
;                         color = TET_Colors[cell - 1]
; ============================================================================

TET_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Reset all TET_* game state, clear 10x20 board, and spawn first piece
    CALL TET_InitState
    CALL TET_SpawnPiece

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

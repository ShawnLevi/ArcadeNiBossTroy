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
    MOV TET_Dirty, 1
    MOV TET_Paused, 0
    MOV TET_SoftTick, 0
    MOV TET_SoftLock, 0
    MOV TET_DasDir, 0
    MOV TET_DasTick, 0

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
; VINZ: UI / RENDERING PROCEDURES
; ============================================================================

; ----------------------------------------------------------------------------
; TET_DrawCell
;   Draws one 2-character playfield cell at board coordinates (DL, DH).
;   Input:  DL = board col (0..9)
;           DH = board row (0..19)
;           AL = cell value (0 = empty, 1..7 = piece type + 1)
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_DrawCell PROC
    PUSH AX
    PUSH BX
    PUSH DX
    PUSH SI

    ; Convert board (col, row) -> screen (col * 2 + SCR_X, row + SCR_Y)
    SHL DL, 1
    ADD DL, TET_BOARD_SCR_X
    ADD DH, TET_BOARD_SCR_Y

    CMP AL, 0
    JE TET_DC_Empty

    ; Look up color attribute = TET_Colors[AL - 1]
    DEC AL
    CMP AL, TET_NUM_PIECES
    JB TET_DC_ColOk
    XOR AL, AL
TET_DC_ColOk:
    XOR AH, AH
    MOV SI, AX
    MOV BX, OFFSET TET_Colors
    MOV BL, [BX+SI]             ; BL = VGA color attribute

    MOV AL, ENG_CH_BLOCK
    CALL ENG_PutChar
    INC DL
    CALL ENG_PutChar
    JMP TET_DC_Done

TET_DC_Empty:
    MOV AL, '.'
    MOV BL, ENG_COL_DARK
    CALL ENG_PutChar
    INC DL
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_PutChar

TET_DC_Done:
    POP SI
    POP DX
    POP BX
    POP AX
    RET
TET_DrawCell ENDP

; ----------------------------------------------------------------------------
; TET_DrawArena
;   Draws the static 80x25 Tetris screen layout: outer frame, banner,
;   10x20 playfield border, NEXT preview box, STATS box, and CONTROLS box.
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_DrawArena PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    ; Outer screen frame
    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, ENG_COL_BLUE
    CALL ENG_DrawBox

    ; Top banner
    MOV DL, 11
    MOV DH, 1
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET TET_Banner
    CALL ENG_DrawText

    ; 10x20 Playfield border (interior cols 18..37, rows 3..22)
    MOV DL, 17
    MOV DH, 2
    MOV CL, 22
    MOV CH, 22
    MOV BL, ENG_COL_CYAN
    CALL ENG_DrawBox

    ; NEXT preview box
    MOV DL, 43
    MOV DH, 2
    MOV CL, 16
    MOV CH, 7
    MOV BL, ENG_COL_MAG
    CALL ENG_DrawBox

    MOV DL, 49
    MOV DH, 2
    MOV BL, ENG_COL_BLMAG
    MOV SI, OFFSET TET_NextLbl
    CALL ENG_DrawText

    ; STATS box (SCORE / LINES / LEVEL)
    MOV DL, 43
    MOV DH, 10
    MOV CL, 16
    MOV CH, 6
    MOV BL, ENG_COL_YEL
    CALL ENG_DrawBox

    MOV DL, 45
    MOV DH, 11
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET TET_ScoreLbl
    CALL ENG_DrawText

    MOV DL, 45
    MOV DH, 12
    MOV BL, ENG_COL_GREEN
    MOV SI, OFFSET TET_LinesLbl
    CALL ENG_DrawText

    MOV DL, 45
    MOV DH, 13
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET TET_LevelLbl
    CALL ENG_DrawText

    ; CONTROLS box
    MOV DL, 43
    MOV DH, 17
    MOV CL, 33
    MOV CH, 7
    MOV BL, ENG_COL_GREEN
    CALL ENG_DrawBox

    MOV DL, 55
    MOV DH, 17
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET TET_CtrlTitle
    CALL ENG_DrawText

    MOV DL, 45
    MOV DH, 18
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET TET_Ctrl1
    CALL ENG_DrawText

    MOV DL, 45
    MOV DH, 19
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET TET_Ctrl2
    CALL ENG_DrawText

    MOV DL, 45
    MOV DH, 20
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET TET_Ctrl3
    CALL ENG_DrawText

    MOV DL, 45
    MOV DH, 21
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET TET_Ctrl4
    CALL ENG_DrawText

    MOV DL, 45
    MOV DH, 22
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET TET_Ctrl5
    CALL ENG_DrawText

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
TET_DrawArena ENDP

; ----------------------------------------------------------------------------
; TET_DrawBoard
;   Renders all 200 cells of TET_Board onto the playfield interior.
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_DrawBoard PROC
    PUSH AX
    PUSH DX
    PUSH SI

    MOV SI, OFFSET TET_Board
    XOR DH, DH                  ; DH = row (0..19)
TET_DBoard_Row:
    XOR DL, DL                  ; DL = col (0..9)
TET_DBoard_Col:
    MOV AL, BYTE PTR [SI]
    CALL TET_DrawCell
    INC SI
    INC DL
    CMP DL, TET_BOARD_W
    JB TET_DBoard_Col

    INC DH
    CMP DH, TET_BOARD_H
    JB TET_DBoard_Row

    POP SI
    POP DX
    POP AX
    RET
TET_DrawBoard ENDP

; ----------------------------------------------------------------------------
; TET_DrawPiece
;   Renders the active falling piece (TET_CurType, TET_CurRot, TET_CurX,
;   TET_CurY) over the playfield, clipping any cells outside [0..9]x[0..19].
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_DrawPiece PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX

    MOV AL, TET_CurType
    MOV AH, TET_CurRot
    CALL TET_GetMask
    MOV BX, AX                  ; BX = 16-bit bitmask

    XOR CH, CH                  ; CH = local row (0..3)
TET_DP_Row:
    XOR CL, CL                  ; CL = local col (0..3)
TET_DP_Col:
    SHL BX, 1
    JNC TET_DP_Next

    ; Signed col = TET_CurX + CL
    MOV DL, TET_CurX
    ADD DL, CL
    CMP DL, 0
    JL TET_DP_Next
    CMP DL, TET_BOARD_W
    JGE TET_DP_Next

    ; Signed row = TET_CurY + CH
    MOV DH, TET_CurY
    ADD DH, CH
    CMP DH, 0
    JL TET_DP_Next
    CMP DH, TET_BOARD_H
    JGE TET_DP_Next

    MOV AL, TET_CurType
    INC AL
    CALL TET_DrawCell

TET_DP_Next:
    INC CL
    CMP CL, 4
    JB TET_DP_Col

    INC CH
    CMP CH, 4
    JB TET_DP_Row

    POP DX
    POP CX
    POP BX
    POP AX
    RET
TET_DrawPiece ENDP

; ----------------------------------------------------------------------------
; TET_DrawNext
;   Clears the NEXT preview box and draws TET_NextType (rotation 0).
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_DrawNext PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; Clear NEXT interior (cols 44..57, rows 3..7)
    MOV DL, 44
    MOV DH, 3
    MOV CL, 14
    MOV CH, 5
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_FillRect

    ; Look up color for TET_NextType
    XOR AH, AH
    MOV AL, TET_NextType
    MOV SI, AX
    MOV BX, OFFSET TET_Colors
    MOV BL, [BX+SI]             ; BL = color attribute

    ; Load 4x4 bitmask for rotation 0
    MOV AL, TET_NextType
    XOR AH, AH
    CALL TET_GetMask
    PUSH BX                     ; Save color attribute on stack
    MOV BX, AX                  ; BX = 16-bit bitmask
    POP AX                      ; AL = color attribute
    PUSH AX                     ; Keep color on stack

    XOR CH, CH                  ; CH = local row (0..3)
TET_DN_Row:
    XOR CL, CL                  ; CL = local col (0..3)
TET_DN_Col:
    SHL BX, 1
    JNC TET_DN_Next

    ; Screen col = TET_NEXT_SCR_X + CL * 2, row = TET_NEXT_SCR_Y + CH
    MOV DL, CL
    SHL DL, 1
    ADD DL, TET_NEXT_SCR_X
    MOV DH, TET_NEXT_SCR_Y
    ADD DH, CH

    POP AX                      ; AL = color attribute
    PUSH AX
    PUSH BX
    MOV BL, AL                  ; BL = color attribute
    MOV AL, ENG_CH_BLOCK
    CALL ENG_PutChar
    INC DL
    CALL ENG_PutChar
    POP BX

TET_DN_Next:
    INC CL
    CMP CL, 4
    JB TET_DN_Col

    INC CH
    CMP CH, 4
    JB TET_DN_Row

    POP AX                      ; Clean saved color off stack
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
TET_DrawNext ENDP

; ----------------------------------------------------------------------------
; TET_DrawHUD
;   Updates SCORE, LINES, and LEVEL numbers inside the STATS box.
;   Preserves: ALL registers
; ----------------------------------------------------------------------------
TET_DrawHUD PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX

    ; Clear previous number values (cols 52..57, rows 11..13)
    MOV DL, 52
    MOV DH, 11
    MOV CL, 6
    MOV CH, 3
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_FillRect

    MOV AX, TET_Score
    MOV DL, 52
    MOV DH, 11
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    MOV AX, TET_Lines
    MOV DL, 52
    MOV DH, 12
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    XOR AH, AH
    MOV AL, TET_Level
    MOV DL, 52
    MOV DH, 13
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    POP DX
    POP CX
    POP BX
    POP AX
    RET
TET_DrawHUD ENDP

; ============================================================================
; VINZ: CONTROLS, GRAVITY & GAME LOOP PROCEDURES
; ============================================================================

; ----------------------------------------------------------------------------
; TET_TryMove
;   Attempts to move the active piece by signed offset (AL, AH).
;   Input:  AL = delta X (signed byte, e.g. -1, 0, +1)
;           AH = delta Y (signed byte, e.g. 0, +1)
;   Output: AX = 1 if moved (updates TET_CurX, TET_CurY, TET_Dirty = 1)
;           AX = 0 if blocked
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_TryMove PROC
    PUSH DX

    MOV DL, TET_CurX
    ADD DL, AL                  ; DL = candidate X
    MOV DH, TET_CurY
    ADD DH, AH                  ; DH = candidate Y

    MOV AL, TET_CurType
    MOV AH, TET_CurRot
    CALL TET_CanPlace           ; AX = 1 if valid, 0 if blocked
    CMP AX, 0
    JE TET_TM_Done

    MOV TET_CurX, DL
    MOV TET_CurY, DH
    MOV TET_Dirty, 1

TET_TM_Done:
    POP DX
    RET
TET_TryMove ENDP

; ----------------------------------------------------------------------------
; TET_TryRotate
;   Attempts clockwise rotation (TET_CurRot + 1) AND 3 with simple wall-kicks
;   (0, -1, +1 horizontally) so pieces near walls still rotate cleanly.
;   Output: AX = 1 if rotated (updates TET_CurRot, TET_CurX, TET_Dirty = 1)
;           AX = 0 if blocked
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_TryRotate PROC
    PUSH BX
    PUSH DX

    MOV BL, TET_CurRot
    INC BL
    AND BL, 03h                 ; BL = candidate rotation (0..3)

    ; Try center (X)
    MOV AL, TET_CurType
    MOV AH, BL
    MOV DL, TET_CurX
    MOV DH, TET_CurY
    CALL TET_CanPlace
    CMP AX, 0
    JNE TET_TR_Apply

    ; Try kick left (X - 1)
    MOV AL, TET_CurType
    MOV AH, BL
    MOV DL, TET_CurX
    DEC DL
    MOV DH, TET_CurY
    CALL TET_CanPlace
    CMP AX, 0
    JNE TET_TR_Apply

    ; Try kick right (X + 1)
    MOV AL, TET_CurType
    MOV AH, BL
    MOV DL, TET_CurX
    INC DL
    MOV DH, TET_CurY
    CALL TET_CanPlace
    CMP AX, 0
    JE TET_TR_Blocked

TET_TR_Apply:
    MOV TET_CurRot, BL
    MOV TET_CurX, DL
    MOV TET_Dirty, 1
    MOV AX, 1
    JMP TET_TR_Done

TET_TR_Blocked:
    XOR AX, AX

TET_TR_Done:
    POP DX
    POP BX
    RET
TET_TryRotate ENDP

; ----------------------------------------------------------------------------
; TET_LockAndSpawn
;   Locks the current piece, clears completed lines, updates NEXT/HUD,
;   and spawns the next piece.
;   Output: AX = 1 if game continues, AX = 0 if topped out (Game Over)
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_LockAndSpawn PROC
    PUSH CX

    CALL TET_LockPiece
    CALL TET_ClearLines         ; AX = lines cleared (0..4)
    CMP AX, 0
    JE TET_LAS_NoLines

    ; Line-clear feedback tone
    MOV AX, 1500
    MOV CX, 35
    CALL ENG_Beep
    JMP TET_LAS_Spawn

TET_LAS_NoLines:
    ; Subtle lock tick
    MOV AX, 3600
    MOV CX, 10
    CALL ENG_Beep

TET_LAS_Spawn:
    CALL TET_SpawnPiece         ; AX = 1 if ok, 0 if top-out
    MOV TET_Dirty, 1
    CALL TET_DrawNext

    POP CX
    RET
TET_LockAndSpawn ENDP

; ----------------------------------------------------------------------------
; TET_HardDrop
;   Drops the active piece straight down until blocked (+2 pts per row),
;   then locks and spawns the next piece.
;   Output: AX = 1 if game continues, AX = 0 if topped out (Game Over)
;   Preserves: all registers except AX
; ----------------------------------------------------------------------------
TET_HardDrop PROC
TET_HD_Loop:
    XOR AL, AL
    MOV AH, 1
    CALL TET_TryMove
    CMP AX, 0
    JE TET_HD_Landed
    ADD TET_Score, 2
    JMP TET_HD_Loop

TET_HD_Landed:
    CALL TET_LockAndSpawn
    RET
TET_HardDrop ENDP

; ============================================================================
; VINZ: GAME ENTRY POINT
; ============================================================================

TET_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Reset all TET_* game state, clear 10x20 board, and spawn first piece
    CALL TET_InitState
    CALL TET_SpawnPiece

    ; 2. Draw initial Tetris arena, board, active piece, next preview, and HUD
    CALL TET_DrawArena
    CALL TET_DrawBoard
    CALL TET_DrawPiece
    CALL TET_DrawNext
    CALL TET_DrawHUD
    MOV TET_Dirty, 0

    ; Install real-time INT 09h keyboard handler (zero BIOS repeat delay)
    CALL ENG_KbdInit

    ; 3. Main game loop (~40 FPS: instant soft drop + smooth DAS + tap rotate)
TET_Loop:
    ; ESC (tap) -> quit back to Arcade Menu
    MOV AL, ENG_SC_ESC
    CALL ENG_ConsumeKey
    CMP AL, 0
    JE TET_ChkPause
    JMP TET_Done

TET_ChkPause:
    ; P (tap) -> toggle Pause
    MOV AL, ENG_SC_P
    CALL ENG_ConsumeKey
    CMP AL, 0
    JE TET_ChkIfPaused

    XOR TET_Paused, 1
    CMP TET_Paused, 1
    JNE TET_Unpaused
    MOV DL, 23
    MOV DH, 12
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET TET_PausedMsg
    CALL ENG_DrawText
    JMP TET_Tick

TET_Unpaused:
    MOV TET_Dirty, 1
    JMP TET_RenderCheck

TET_ChkIfPaused:
    CMP TET_Paused, 1
    JNE TET_ActiveInput
    JMP TET_Tick

TET_ActiveInput:
    ; Rotate (tap): Arrow Up or W
    MOV AL, ENG_SC_UP
    CALL ENG_ConsumeKey
    CMP AL, 0
    JNE TET_DoRotate
    MOV AL, ENG_SC_W
    CALL ENG_ConsumeKey
    CMP AL, 0
    JE TET_ChkHardDrop
TET_DoRotate:
    CALL TET_TryRotate

TET_ChkHardDrop:
    ; Hard Drop (tap): Space
    MOV AL, ENG_SC_SPACE
    CALL ENG_ConsumeKey
    CMP AL, 0
    JE TET_ChkHoriz
    CALL TET_HardDrop
    CMP AX, 0
    JNE TET_HD_Ok
    JMP TET_HandleTopOut
TET_HD_Ok:
    MOV TET_SoftLock, 1
    JMP TET_RenderCheck

TET_ChkHoriz:
    ; Horizontal move (held Left/A or Right/D) with crisp DAS auto-shift
    XOR BL, BL                  ; BL = desired dir (-1, 0, +1)
    MOV AL, ENG_SC_LEFT
    CALL ENG_IsKeyDown
    CMP AL, 0
    JNE TET_WantLeft
    MOV AL, ENG_SC_A
    CALL ENG_IsKeyDown
    CMP AL, 0
    JE TET_ChkWantRight
TET_WantLeft:
    MOV BL, -1
    JMP TET_ApplyDas

TET_ChkWantRight:
    MOV AL, ENG_SC_RGHT
    CALL ENG_IsKeyDown
    CMP AL, 0
    JNE TET_WantRight
    MOV AL, ENG_SC_D
    CALL ENG_IsKeyDown
    CMP AL, 0
    JE TET_ApplyDas
TET_WantRight:
    MOV BL, 1

TET_ApplyDas:
    CMP BL, 0
    JNE TET_DasHeld
    MOV TET_DasDir, 0
    MOV TET_DasTick, 0
    JMP TET_ChkSoftDrop

TET_DasHeld:
    CMP BL, TET_DasDir
    JE TET_DasRepeat
    ; Fresh press: move immediately, then wait 6 frames (150ms) before repeat
    MOV TET_DasDir, BL
    MOV TET_DasTick, 6
    MOV AL, BL
    XOR AH, AH
    CALL TET_TryMove
    JMP TET_ChkSoftDrop

TET_DasRepeat:
    DEC TET_DasTick
    JNZ TET_ChkSoftDrop
    ; Smooth auto-shift every 2 frames (50ms)
    MOV TET_DasTick, 2
    MOV AL, BL
    XOR AH, AH
    CALL TET_TryMove

TET_ChkSoftDrop:
    ; True Soft Drop (held Down or S): instant start, 20 rows/sec, zero lag
    MOV AL, ENG_SC_DOWN
    CALL ENG_IsKeyDown
    CMP AL, 0
    JNE TET_DownHeld
    MOV AL, ENG_SC_S
    CALL ENG_IsKeyDown
    CMP AL, 0
    JNE TET_DownHeld

    ; Down released: reset soft drop timer & lock-release guard
    MOV TET_SoftTick, 0
    MOV TET_SoftLock, 0
    JMP TET_CheckGravity

TET_DownHeld:
    CMP TET_SoftLock, 1
    JE TET_CheckGravity         ; Wait for Down release after previous lock

    CMP TET_SoftTick, 0
    JE TET_DoSoftStep
    DEC TET_SoftTick
    JMP TET_RenderCheck

TET_DoSoftStep:
    MOV TET_SoftTick, 2         ; Next soft-drop step in 50ms
    XOR AL, AL
    MOV AH, 1
    CALL TET_TryMove
    CMP AX, 0
    JE TET_SoftLockPiece
    INC TET_Score
    MOV TET_GravTick, 0
    JMP TET_RenderCheck

TET_SoftLockPiece:
    MOV TET_SoftLock, 1         ; Do not slam the newly spawned piece
    CALL TET_LockAndSpawn
    CMP AX, 0
    JNE TET_SLP_Ok
    JMP TET_HandleTopOut
TET_SLP_Ok:
    JMP TET_RenderCheck

TET_CheckGravity:
    INC TET_GravTick
    MOV AL, TET_GravDelay
    SHL AL, 1                   ; Scale 50ms delay to 25ms frame ticks
    CMP TET_GravTick, AL
    JB TET_RenderCheck

    MOV TET_GravTick, 0
    XOR AL, AL
    MOV AH, 1
    CALL TET_TryMove
    CMP AX, 0
    JNE TET_RenderCheck

    CALL TET_LockAndSpawn
    CMP AX, 0
    JE TET_HandleTopOut

TET_RenderCheck:
    CMP TET_Dirty, 0
    JE TET_Tick

    MOV TET_Dirty, 0
    CALL TET_DrawBoard
    CALL TET_DrawPiece
    CALL TET_DrawHUD

TET_Tick:
    MOV AX, 25                  ; ~40 FPS real-time pacing
    CALL ENG_Delay
    JMP TET_Loop

TET_HandleTopOut:
    CALL TET_DrawBoard
    CALL TET_DrawHUD
    MOV DL, 23
    MOV DH, 12
    MOV BL, ENG_COL_BLRED
    MOV SI, OFFSET TET_TopOutMsg
    CALL ENG_DrawText

    MOV AX, 4500
    MOV CX, 120
    CALL ENG_Beep
    MOV AX, 6000
    MOV CX, 180
    CALL ENG_Beep
    MOV AX, 400
    CALL ENG_Delay

TET_Done:
    CALL ENG_KbdDone
    MOV AX, TET_Score           ; Return final score in AX

    POP SI
    POP DX
    POP CX
    POP BX
    RET
TET_Play ENDP

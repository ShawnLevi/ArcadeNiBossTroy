; ============================================================================
; src\brk_code.inc - Breakout Game Code (Prefix: BRK_)
; Owner  : Jhaztene Monte (adapted to ArcadeNiBossTroy ENG_/BRK_ contract)
; Branch : breakout
; ============================================================================
; Contract:
;   - Entry point: BRK_Play (called by MNU_Run)
;   - Resets all internal state on every call (replay-safe)
;   - Supports A/D or Left/Right arrows, SPACE/W launch, P pause, ESC quit
;   - Preserves all modified registers except AX; returns final score in AX
;   - Pure 8086 compatible with both MASM and TASM (1-pass safe ordering)
; ============================================================================

; ----------------------------------------------------------------------------
; BRK_DrawBrick
;   Draws or erases one 4-char colored brick.
;   Input:  BL = brick col (0..14), BH = brick row (0..4)
;           CL = 1 to draw, 0 to erase
; ----------------------------------------------------------------------------
BRK_DrawBrick PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; Look up row color from BRK_Attr[BH]
    XOR AH, AH
    MOV AL, BH
    MOV SI, AX
    MOV CH, BRK_Attr[SI]        ; CH = brick color attribute

    ; Screen X = BL * 4 + 10
    MOV AL, BL
    SHL AL, 1
    SHL AL, 1
    ADD AL, 10
    MOV DL, AL

    ; Screen Y = BH + 3
    MOV AL, BH
    ADD AL, 3
    MOV DH, AL

    CMP CL, 0
    JE BRK_DB_Erase

    ; Draw 4-char brick: 0DEh 0DBh 0DBh 0DDh
    MOV BL, CH
    MOV AL, 0DEh
    CALL ENG_PutChar
    INC DL
    MOV AL, 0DBh
    CALL ENG_PutChar
    INC DL
    CALL ENG_PutChar
    INC DL
    MOV AL, 0DDh
    CALL ENG_PutChar
    JMP BRK_DB_Done

BRK_DB_Erase:
    MOV BL, ENG_COL_NORM
    MOV AL, ' '
    CALL ENG_PutChar
    INC DL
    CALL ENG_PutChar
    INC DL
    CALL ENG_PutChar
    INC DL
    CALL ENG_PutChar

BRK_DB_Done:
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
BRK_DrawBrick ENDP

; ----------------------------------------------------------------------------
; BRK_MkBricks
;   Initializes and draws all 75 bricks (5 rows x 15 cols).
; ----------------------------------------------------------------------------
BRK_MkBricks PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH SI

    MOV BRK_Left, 75
    XOR BH, BH                  ; Row 0..4

BRK_MB_Row:
    XOR BL, BL                  ; Col 0..14
BRK_MB_Col:
    MOV AL, BH
    MOV CL, 15
    MUL CL
    XOR CH, CH
    MOV CL, BL
    ADD AX, CX
    MOV SI, AX
    MOV BYTE PTR BRK_Bricks[SI], 1

    MOV CL, 1
    CALL BRK_DrawBrick

    INC BL
    CMP BL, 15
    JB BRK_MB_Col

    INC BH
    CMP BH, 5
    JB BRK_MB_Row

    POP SI
    POP CX
    POP BX
    POP AX
    RET
BRK_MkBricks ENDP

; ----------------------------------------------------------------------------
; BRK_DrawPaddle
;   Clears paddle row (Y=22, X=10..69) and draws 9-char cyan paddle at BRK_Px.
; ----------------------------------------------------------------------------
BRK_DrawPaddle PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX

    ; Clear entire paddle track
    MOV DL, 10
    MOV DH, 22
    MOV CL, 60
    MOV CH, 1
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_FillRect

    ; Draw 9-char bright cyan paddle
    MOV DL, BRK_Px
    MOV DH, 22
    MOV CL, 9
    MOV CH, 1
    MOV AL, ENG_CH_BLOCK
    MOV BL, ENG_COL_CYAN
    CALL ENG_FillRect

    POP DX
    POP CX
    POP BX
    POP AX
    RET
BRK_DrawPaddle ENDP

; ----------------------------------------------------------------------------
; BRK_Hud
;   Updates score, lives, and session high score on top HUD bar (row 0).
; ----------------------------------------------------------------------------
BRK_Hud PROC
    PUSH AX
    PUSH BX
    PUSH DX

    ; Update local Breakout high score if beaten
    MOV AX, BRK_Score
    CMP AX, BRK_HiScore
    JBE BRK_HD_Draw
    MOV BRK_HiScore, AX

BRK_HD_Draw:
    MOV AX, BRK_Score
    MOV DL, 18
    MOV DH, 0
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    MOV AL, BRK_Lives
    ADD AL, '0'
    MOV DL, 31
    MOV DH, 0
    MOV BL, ENG_COL_YEL
    CALL ENG_PutChar

    MOV AX, BRK_HiScore
    MOV DL, 37
    MOV DH, 0
    MOV BL, ENG_COL_GREEN
    CALL ENG_PrintNum

    POP DX
    POP BX
    POP AX
    RET
BRK_Hud ENDP

; ----------------------------------------------------------------------------
; BRK_ServeBall
;   Parks the ball centered on top of the paddle before launch.
; ----------------------------------------------------------------------------
BRK_ServeBall PROC
    PUSH AX
    PUSH BX
    PUSH DX

    ; Erase previous ball only if already placed on arena
    CMP BRK_By, 0
    JE BRK_SB_Place
    MOV DL, BRK_Bx
    MOV DH, BRK_By
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_PutChar

BRK_SB_Place:
    MOV AL, BRK_Px
    ADD AL, 4
    MOV BRK_Bx, AL
    MOV BRK_By, 21

    MOV DL, AL
    MOV DH, 21
    MOV AL, 07h                 ; Centered dot/ball glyph
    MOV BL, ENG_COL_WHITE
    CALL ENG_PutChar

    POP DX
    POP BX
    POP AX
    RET
BRK_ServeBall ENDP

; ----------------------------------------------------------------------------
; BRK_Reset
;   Resets serve state, redraws paddle, and places ball on paddle.
; ----------------------------------------------------------------------------
BRK_Reset PROC
    MOV BRK_Serve, 1
    MOV BRK_Cnt, 0
    CALL BRK_DrawPaddle
    CALL BRK_ServeBall
    RET
BRK_Reset ENDP

; ----------------------------------------------------------------------------
; BRK_DoPause
;   Displays blinking PAUSED banner on row 12 until user presses any key.
; ----------------------------------------------------------------------------
BRK_DoPause PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV DL, 28
    MOV DH, 12
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET BRK_TxtPaused
    CALL ENG_DrawText

    CALL ENG_FlushKeys
    CALL ENG_WaitKey

    ; Erase pause banner
    MOV DL, 28
    MOV DH, 12
    MOV CL, 24
    MOV CH, 1
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_FillRect

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
BRK_DoPause ENDP

; ----------------------------------------------------------------------------
; BRK_Walls
;   Bounces candidate position (BRK_Nx, BRK_Ny) off left/right/top walls.
; ----------------------------------------------------------------------------
BRK_Walls PROC
    PUSH AX
    PUSH CX

    MOV AL, BRK_Nx
    CMP AL, 10
    JAE BRK_WL_Right
    MOV AH, 20
    SUB AH, AL
    MOV BRK_Nx, AH
    NEG BYTE PTR BRK_Dx
    JMP BRK_WL_Top

BRK_WL_Right:
    CMP AL, 69
    JBE BRK_WL_Top
    MOV AH, 138
    SUB AH, AL
    MOV BRK_Nx, AH
    NEG BYTE PTR BRK_Dx

BRK_WL_Top:
    CMP BRK_Ny, 2
    JAE BRK_WL_Done
    MOV BRK_Ny, 2
    MOV BRK_Dy, 1

BRK_WL_Done:
    POP CX
    POP AX
    RET
BRK_Walls ENDP

; ----------------------------------------------------------------------------
; BRK_HitBricks
;   Checks if (BRK_Nx, BRK_Ny) hits a live brick; removes it & updates score.
;   Output: AL = 1 if brick hit, 0 otherwise
; ----------------------------------------------------------------------------
BRK_HitBricks PROC
    PUSH BX
    PUSH CX
    PUSH SI

    MOV AL, BRK_Ny
    CMP AL, 3
    JB BRK_HB_None
    CMP AL, 7
    JA BRK_HB_None

    SUB AL, 3
    MOV CH, AL                  ; Brick row 0..4

    MOV AL, BRK_Nx
    SUB AL, 10
    SHR AL, 1
    SHR AL, 1                   ; Brick col = (Nx - 10) / 4
    MOV CL, AL

    MOV AL, CH
    MOV BL, 15
    MUL BL
    XOR BH, BH
    MOV BL, CL
    ADD AX, BX
    MOV SI, AX

    CMP BYTE PTR BRK_Bricks[SI], 0
    JE BRK_HB_None

    ; Destroy brick, award +10 points, bounce vertically
    MOV BYTE PTR BRK_Bricks[SI], 0
    DEC BRK_Left
    ADD BRK_Score, 10

    MOV BL, CL
    MOV BH, CH
    XOR CL, CL                  ; CL = 0 -> erase
    CALL BRK_DrawBrick

    NEG BYTE PTR BRK_Dy
    CALL BRK_Hud

    MOV AX, 1400
    MOV CX, 10
    CALL ENG_Beep

    MOV AL, 1
    JMP BRK_HB_Done

BRK_HB_None:
    XOR AL, AL

BRK_HB_Done:
    POP SI
    POP CX
    POP BX
    RET
BRK_HitBricks ENDP

; ----------------------------------------------------------------------------
; BRK_HitPaddle
;   Handles paddle collision on row 22.
;   Output: AL = 1 if ball missed paddle (lost), 0 otherwise
; ----------------------------------------------------------------------------
BRK_HitPaddle PROC
    PUSH CX
    PUSH SI

    MOV AL, BRK_Ny
    CMP AL, 22
    JB BRK_HP_Ok
    JNE BRK_HP_Lost

    CMP BYTE PTR BRK_Dy, 0
    JL BRK_HP_Ok

    MOV AL, BRK_Nx
    SUB AL, BRK_Px
    INC AL
    CMP AL, 10
    JA BRK_HP_Lost

    CMP AL, 0
    JNE BRK_HP_ChkR
    MOV AL, 1
BRK_HP_ChkR:
    CMP AL, 10
    JNE BRK_HP_Lookup
    MOV AL, 9

BRK_HP_Lookup:
    DEC AL                      ; Hit offset 0..8
    XOR AH, AH
    MOV SI, AX
    MOV AL, BRK_DxTab[SI]
    CMP AL, 0
    JNE BRK_HP_SetDx
    MOV AL, 1
    CMP BYTE PTR BRK_Dx, 0
    JGE BRK_HP_SetDx
    MOV AL, 0FFh

BRK_HP_SetDx:
    MOV BRK_Dx, AL
    MOV BRK_Dy, 0FFh
    MOV BRK_Ny, 21

    MOV AX, 2200
    MOV CX, 10
    CALL ENG_Beep

BRK_HP_Ok:
    XOR AL, AL
    JMP BRK_HP_Done

BRK_HP_Lost:
    MOV AL, 1

BRK_HP_Done:
    POP SI
    POP CX
    RET
BRK_HitPaddle ENDP

; ----------------------------------------------------------------------------
; BRK_Move
;   Advances ball by one step.
;   Output: AL = 1 if ball was lost below paddle, 0 otherwise
; ----------------------------------------------------------------------------
BRK_Move PROC
    PUSH BX
    PUSH DX

    ; Erase old ball
    MOV DL, BRK_Bx
    MOV DH, BRK_By
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_PutChar

    ; Candidate next position
    MOV AL, BRK_Bx
    ADD AL, BRK_Dx
    MOV BRK_Nx, AL

    MOV AL, BRK_By
    ADD AL, BRK_Dy
    MOV BRK_Ny, AL

    CALL BRK_Walls
    CALL BRK_HitBricks
    CMP AL, 0
    JNE BRK_MV_Draw

    CALL BRK_HitPaddle
    CMP AL, 0
    JNE BRK_MV_Lost

    MOV AL, BRK_Nx
    MOV BRK_Bx, AL
    MOV AL, BRK_Ny
    MOV BRK_By, AL

BRK_MV_Draw:
    MOV DL, BRK_Bx
    MOV DH, BRK_By
    MOV AL, 07h
    MOV BL, ENG_COL_WHITE
    CALL ENG_PutChar
    XOR AL, AL
    JMP BRK_MV_Done

BRK_MV_Lost:
    MOV AL, 1

BRK_MV_Done:
    POP DX
    POP BX
    RET
BRK_Move ENDP

; ----------------------------------------------------------------------------
; BRK_LostLife
;   Decrements lives; returns AL = 1 if no lives left (game over), else 0.
; ----------------------------------------------------------------------------
BRK_LostLife PROC
    PUSH CX

    DEC BRK_Lives
    CALL BRK_Hud

    MOV AX, 3800
    MOV CX, 80
    CALL ENG_Beep

    CMP BRK_Lives, 0
    JE BRK_LL_Over

    CALL BRK_Reset
    XOR AL, AL
    JMP BRK_LL_Done

BRK_LL_Over:
    MOV AL, 1

BRK_LL_Done:
    POP CX
    RET
BRK_LostLife ENDP

; ----------------------------------------------------------------------------
; BRK_NextLevel
;   Awards +100 clear bonus, speeds up at level 4, and rebuilds all 75 bricks.
; ----------------------------------------------------------------------------
BRK_NextLevel PROC
    PUSH AX
    PUSH CX

    ADD BRK_Score, 100
    INC BRK_Level
    CMP BRK_Level, 4
    JB BRK_NL_Build
    MOV BRK_Delay, 2

BRK_NL_Build:
    MOV AX, 1200
    MOV CX, 60
    CALL ENG_Beep

    CALL BRK_MkBricks
    CALL BRK_Hud
    CALL BRK_Reset

    POP CX
    POP AX
    RET
BRK_NextLevel ENDP

; ----------------------------------------------------------------------------
; BRK_Key
;   Polls real-time INT 09h key states each frame (~40 FPS):
;     - ESC (tap)           : quit (CF = 1)
;     - P (tap)             : pause
;     - Left / A (held)     : smooth paddle slide left (-2 cols/frame)
;     - Right / D (held)    : smooth paddle slide right (+2 cols/frame)
;     - Space / W / Up (tap): launch ball when serving
;   Output: CF = 1 if ESC pressed, CF = 0 otherwise
; ----------------------------------------------------------------------------
BRK_Key PROC
    PUSH AX

    ; ESC -> quit cleanly
    MOV AL, ENG_SC_ESC
    CALL ENG_ConsumeKey
    CMP AL, 0
    JE BRK_KY_ChkP
    STC
    JMP BRK_KY_Done

BRK_KY_ChkP:
    MOV AL, ENG_SC_P
    CALL ENG_ConsumeKey
    CMP AL, 0
    JE BRK_KY_ChkL
    CALL BRK_DoPause
    CLC
    JMP BRK_KY_Done

BRK_KY_ChkL:
    ; Held Left or A -> glide paddle left smoothly
    MOV AL, ENG_SC_LEFT
    CALL ENG_IsKeyDown
    CMP AL, 0
    JNE BRK_KY_DoLeft
    MOV AL, ENG_SC_A
    CALL ENG_IsKeyDown
    CMP AL, 0
    JE BRK_KY_ChkR

BRK_KY_DoLeft:
    MOV AL, BRK_Px
    SUB AL, 2
    CMP AL, 10
    JAE BRK_KY_SetL
    MOV AL, 10
BRK_KY_SetL:
    CMP AL, BRK_Px
    JE BRK_KY_ChkLaunch
    MOV BRK_Px, AL
    CALL BRK_DrawPaddle
    JMP BRK_KY_ChkLaunch

BRK_KY_ChkR:
    ; Held Right or D -> glide paddle right smoothly
    MOV AL, ENG_SC_RGHT
    CALL ENG_IsKeyDown
    CMP AL, 0
    JNE BRK_KY_DoRight
    MOV AL, ENG_SC_D
    CALL ENG_IsKeyDown
    CMP AL, 0
    JE BRK_KY_ChkLaunch

BRK_KY_DoRight:
    MOV AL, BRK_Px
    ADD AL, 2
    CMP AL, 61
    JBE BRK_KY_SetR
    MOV AL, 61
BRK_KY_SetR:
    CMP AL, BRK_Px
    JE BRK_KY_ChkLaunch
    MOV BRK_Px, AL
    CALL BRK_DrawPaddle

BRK_KY_ChkLaunch:
    MOV AL, ENG_SC_SPACE
    CALL ENG_ConsumeKey
    CMP AL, 0
    JNE BRK_KY_Launch
    MOV AL, ENG_SC_W
    CALL ENG_ConsumeKey
    CMP AL, 0
    JNE BRK_KY_Launch
    MOV AL, ENG_SC_UP
    CALL ENG_ConsumeKey
    CMP AL, 0
    JE BRK_KY_Clear

BRK_KY_Launch:
    CMP BRK_Serve, 0
    JE BRK_KY_Clear
    MOV BRK_Serve, 0
    MOV AX, 2
    CALL ENG_RandRange          ; AX = 0 or 1
    SHL AL, 1
    DEC AL                      ; AL = -1 or +1
    MOV BRK_Dx, AL
    MOV BRK_Dy, 0FFh            ; Launch upward

BRK_KY_Clear:
    CLC

BRK_KY_Done:
    POP AX
    RET
BRK_Key ENDP

; ----------------------------------------------------------------------------
; BRK_Play
;   Main Breakout entry point (called by MNU_Run).
;   Returns final unsigned 16-bit score in AX.
; ----------------------------------------------------------------------------
BRK_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Clear screen & draw HUD header (row 0)
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV DL, 2
    MOV DH, 0
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET BRK_TxtTitle
    CALL ENG_DrawText

    MOV DL, 12
    MOV DH, 0
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET BRK_TxtScore
    CALL ENG_DrawText

    MOV DL, 25
    MOV DH, 0
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET BRK_TxtLives
    CALL ENG_DrawText

    MOV DL, 34
    MOV DH, 0
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET BRK_TxtHi
    CALL ENG_DrawText

    MOV DL, 48
    MOV DH, 0
    MOV BL, ENG_COL_DARK
    MOV SI, OFFSET BRK_TxtHelp
    CALL ENG_DrawText

    ; 2. Draw arena border (cols 9..70, rows 1..24)
    MOV DL, 9
    MOV DH, 1
    MOV CL, 62
    MOV CH, 24
    MOV BL, ENG_COL_BLUE
    CALL ENG_DrawBox

    ; 3. Reset all internal Breakout game state
    MOV BRK_Score, 0
    MOV BRK_Lives, 3
    MOV BRK_Delay, 3
    MOV BRK_Px, 31
    MOV BRK_Level, 1
    MOV BRK_Bx, 0
    MOV BRK_By, 0

    CALL BRK_MkBricks
    CALL BRK_Hud
    CALL BRK_Reset
    CALL ENG_KbdInit

    ; 4. Main game loop (~40 FPS real-time input + smooth paddle glide)
BRK_Loop:
    MOV AX, 25
    CALL ENG_Delay

    CALL BRK_Key
    JC BRK_Exit

    CMP BRK_Serve, 0
    JE BRK_Playing
    CALL BRK_ServeBall
    JMP BRK_Loop

BRK_Playing:
    INC BRK_Cnt
    MOV AL, BRK_Cnt
    CMP AL, BRK_Delay
    JB BRK_Loop
    MOV BRK_Cnt, 0

    CALL BRK_Move
    CMP AL, 0
    JE BRK_ChkClear

    CALL BRK_LostLife
    CMP AL, 0
    JE BRK_Loop
    JMP BRK_Exit

BRK_ChkClear:
    CMP BRK_Left, 0
    JNE BRK_Loop
    CALL BRK_NextLevel
    JMP BRK_Loop

BRK_Exit:
    CALL ENG_KbdDone
    MOV AX, BRK_Score           ; Return final score in AX

    POP SI
    POP DX
    POP CX
    POP BX
    RET
BRK_Play ENDP

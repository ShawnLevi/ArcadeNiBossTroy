; ============================================================================
; src\brk_data.inc - Breakout Game Data (Prefix: BRK_)
; Owner  : Jhaztene Monte (adapted to ArcadeNiBossTroy ENG_/BRK_ contract)
; Branch : breakout
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
; ============================================================================

; HUD strings
BRK_TxtTitle    DB 'BREAKOUT', 0
BRK_TxtScore    DB 'SCORE:', 0
BRK_TxtLives    DB 'LIVES:', 0
BRK_TxtHi       DB 'HI:', 0
BRK_TxtHelp     DB 'A/D:Move SPACE:Go P:Pause ESC', 0
BRK_TxtPaused   DB ' PAUSED - PRESS ANY KEY ', 0

; Breakout state (reset inside BRK_Play on every call except BRK_HiScore)
BRK_Px          DB 31           ; Paddle left X (10..61, width 9)
BRK_Bx          DB 0            ; Ball current X
BRK_By          DB 0            ; Ball current Y
BRK_Dx          DB 1            ; Ball velocity X (signed byte)
BRK_Dy          DB 0FFh         ; Ball velocity Y (-1 up, +1 down)
BRK_Nx          DB 0            ; Ball next X
BRK_Ny          DB 0            ; Ball next Y
BRK_Serve       DB 1            ; 1 = waiting on paddle to launch
BRK_Lives       DB 3            ; Remaining lives
BRK_Level       DB 1            ; Current level (speeds up at level 4)
BRK_Delay       DB 2            ; Frame divider for ball speed
BRK_Cnt         DB 0            ; Frame counter
BRK_Score       DW 0            ; Current score
BRK_HiScore     DW 0            ; Session Breakout high score
BRK_Left        DW 75           ; Bricks remaining (5 rows x 15 cols)

; Paddle hit offset -> horizontal bounce speed table (-2..+2)
BRK_DxTab       DB -2, -2, -1, -1, 0, 1, 1, 2, 2

; 5 brick row colors: bright red, yellow, green, cyan, magenta
BRK_Attr        DB 0Ch, 0Eh, 0Ah, 0Bh, 0Dh

; Brick grid: 5 rows x 15 cols = 75 bytes (1 = alive, 0 = broken)
BRK_Bricks      DB 75 DUP(0)

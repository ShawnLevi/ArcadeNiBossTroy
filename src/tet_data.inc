; ============================================================================
; src\tet_data.inc - Tetris Game Data & Shared Contract (Prefix: TET_)
; ============================================================================
; Roles (Branch: tetris):
;   - Jhondel Presbitero: Core Logic (board, 28-word bitmasks, collision,
;                         locking, line clearing, spawning)
;   - Vinz Tan:           UI/Controls & QA (arena/HUD drawing, input, gravity)
;
; Rules:
;   - NO segment directives (.MODEL/.STACK/.DATA/.CODE/END) in .INC files.
;   - Prefix EVERY constant and variable with TET_.
; ============================================================================

; ----------------------------------------------------------------------------
; Board & Piece Constants
; ----------------------------------------------------------------------------
TET_BOARD_W     EQU 10          ; Playfield width in cells (cols 0..9)
TET_BOARD_H     EQU 20          ; Playfield height in cells (rows 0..19)
TET_BOARD_SIZE  EQU 200         ; TET_BOARD_W * TET_BOARD_H
TET_NUM_PIECES  EQU 7           ; 7 standard tetrominoes (0..6)
TET_SPAWN_X     EQU 3           ; Default spawn X (signed byte, col 3)
TET_SPAWN_Y     EQU 0           ; Default spawn Y (signed byte, row 0)

; ----------------------------------------------------------------------------
; 10x20 Playfield Board (Row-Major: index = row * 10 + col)
;   0    = empty cell
;   1..7 = locked cell (piece type + 1; use TET_Colors[val - 1] for VGA color)
; ----------------------------------------------------------------------------
TET_Board       DB 200 DUP(0)   ; 10 x 20 = TET_BOARD_SIZE

; ----------------------------------------------------------------------------
; 28-Word 4x4 Piece Bitmask Table (7 Pieces x 4 Clockwise Rotations)
;   Indexing: word index = (type * 4 + rot), byte offset = (type * 4 + rot) * 2
;   Bit layout (MSB -> LSB):
;     Row 0: bits 15..12   Row 1: bits 11..8
;     Row 2: bits  7..4    Row 3: bits  3..0
;   Rotation: next_rot = (TET_CurRot + 1) AND 3
; ----------------------------------------------------------------------------
TET_Shapes      DW 00F00h, 02222h, 000F0h, 04444h  ; 0: I (Cyan)
                DW 06600h, 06600h, 06600h, 06600h  ; 1: O (Yellow)
                DW 04E00h, 04640h, 00E40h, 04C40h  ; 2: T (Magenta)
                DW 06C00h, 04620h, 006C0h, 08C40h  ; 3: S (Green)
                DW 0C600h, 02640h, 00C60h, 04C80h  ; 4: Z (Red)
                DW 08E00h, 06440h, 00E20h, 044C0h  ; 5: J (Blue)
                DW 02E00h, 04460h, 00E80h, 0C440h  ; 6: L (Brown/Orange)

; VGA color attribute for each piece type 0..6 (for Vinz's renderer)
TET_Colors      DB ENG_COL_CYAN    ; 0: I
                DB ENG_COL_YEL     ; 1: O
                DB ENG_COL_MAG     ; 2: T
                DB ENG_COL_GREEN   ; 3: S
                DB ENG_COL_RED     ; 4: Z
                DB ENG_COL_BLUE    ; 5: J
                DB 06h             ; 6: L (Brown/Orange on black)

; Score awarded for clearing 0, 1, 2, 3, or 4 lines in a single lock
TET_LineScores  DW 0, 100, 300, 500, 800

; ----------------------------------------------------------------------------
; Active Piece & Game State (Shared Contract between Jhondel & Vinz)
;   All variables below are reset by TET_InitState at the start of TET_Play.
; ----------------------------------------------------------------------------
TET_CurType     DB 0            ; Active piece type (0..6)
TET_CurRot      DB 0            ; Active piece rotation (0..3)
TET_CurX        DB 0            ; Active piece top-left X (signed: -2..9)
TET_CurY        DB 0            ; Active piece top-left Y (signed: -2..19)
TET_NextType    DB 0            ; Upcoming piece type (0..6) for HUD preview

TET_Score       DW 0            ; Unsigned 16-bit score (returned in AX)
TET_Lines       DW 0            ; Total lines cleared
TET_Level       DB 1            ; Current speed level (starts at 1)
TET_GameOver    DB 0            ; 0 = playing, 1 = topped out / game over
TET_GravTick    DB 0            ; Frame counter for gravity drop (for Vinz)
TET_GravDelay   DB 10           ; Frames per gravity step (decreases w/ level)
TET_Dirty       DB 1            ; 1 = redraw playfield & HUD on next frame
TET_Paused      DB 0            ; 1 = game paused
TET_SoftTick    DB 0            ; Soft-drop cadence counter (25ms frames)
TET_SoftLock    DB 0            ; 1 = wait for Down release after lock
TET_DasDir      DB 0            ; Held horizontal dir (-1=L, 0=none, +1=R)
TET_DasTick     DB 0            ; DAS horizontal auto-shift timer

; ----------------------------------------------------------------------------
; Screen Layout Constants (80x25 Text Mode)
; ----------------------------------------------------------------------------
TET_BOARD_SCR_X EQU 18          ; Playfield interior left col (cols 18..37)
TET_BOARD_SCR_Y EQU 3           ; Playfield interior top row (rows 3..22)
TET_NEXT_SCR_X  EQU 47          ; Next-piece 4x4 preview left col
TET_NEXT_SCR_Y  EQU 4           ; Next-piece 4x4 preview top row

; ----------------------------------------------------------------------------
; UI & HUD Strings
; ----------------------------------------------------------------------------
TET_Banner      DB 'A R C A D E   N I   B O S S   T R O Y   -   T E T R I S', 0
TET_NextLbl     DB 'NEXT', 0
TET_ScoreLbl    DB 'SCORE:', 0
TET_LinesLbl    DB 'LINES:', 0
TET_LevelLbl    DB 'LEVEL:', 0
TET_CtrlTitle   DB 'CONTROLS', 0
TET_Ctrl1       DB '<- / -> or A/D : Move', 0
TET_Ctrl2       DB 'UP      or W   : Rotate', 0
TET_Ctrl3       DB 'DOWN    or S   : Soft Drop', 0
TET_Ctrl4       DB 'SPACE          : Hard Drop', 0
TET_Ctrl5       DB 'P : Pause   ESC : Quit', 0
TET_PausedMsg   DB '  PAUSED  ', 0
TET_TopOutMsg   DB ' TOP OUT! ', 0

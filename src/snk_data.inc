; ============================================================================
; src\snk_data.inc - Snake Game Data (Prefix: SNK_) - Member 2
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
;       Prefix EVERY symbol with SNK_ to avoid collisions.
; ============================================================================

SNK_Score       DW 0

; TODO (Member 2): Add snake body coordinate arrays, length, direction,   --> OK bossyeng
;                  food coordinates, and speed variables here.      -> OK bossss
;TARA BOSSSSSSSSSINGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGG TODO TODO TODO TODOOOOOO <3

; ---- Snake body (each segment has an X and a Y) ----
SNK_MAXLEN      EQU 200             ; max snake length
SNK_BodyX       DB SNK_MAXLEN DUP(0) ; column of each segment
SNK_BodyY       DB SNK_MAXLEN DUP(0) ; row of each segment
SNK_Len         DW 0                ; current length

; ---- Direction (-1, 0, or 1) ----
SNK_DirX        DB 0                ; 1 = right, -1 = left
SNK_DirY        DB 0                ; 1 = down,  -1 = up
SNK_NextDX      DB 1                ; Buffered next X direction
SNK_NextDY      DB 0                ; Buffered next Y direction

; ---- Food position ----
SNK_FoodX       DB 0
SNK_FoodY       DB 0

; ---- Speed (delay in ms, smaller = faster) ----
SNK_Speed       DW 100
SNK_AccMs       DW 0                ; Accumulated ms in 20ms sub-ticks


SNK_Title       DB '  S N A K E   (STARTER STUB)  ', 0
SNK_Msg1        DB 'Member 2 branch: snake', 0
SNK_Msg2        DB 'Press [SPACE] to add +10 test score', 0
SNK_Msg3        DB 'Press [ESC]   to end game & return to Menu', 0
SNK_ScoreLbl    DB 'SCORE: ', 0
; ---- Easter Egg Jumpscare (at 20 foods / 200 pts) ----
SNK_Scare1      DB '      .-------.      ', 0
SNK_Scare2      DB '     /  _   _  \     ', 0
SNK_Scare3      DB '    |  (o) (o)  |    ', 0
SNK_Scare4      DB '    |     ^     |    ', 0
SNK_Scare5      DB '     \  |||||  /     ', 0
SNK_Scare6      DB '      `-------`      ', 0
SNK_Scare7      DB '   B O O O O ! ! !   ', 0

; ============================================================================
; src\snk_data.inc - Snake Game Data (Prefix: SNK_) - Member 2
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
;       Prefix EVERY symbol with SNK_ to avoid collisions.
; ============================================================================

SNK_Score       DW 0

; TODO (Member 2): Add snake body coordinate arrays, length, direction,
;                  food coordinates, and speed variables here.

SNK_Title       DB '  S N A K E   (STARTER STUB)  ', 0
SNK_Msg1        DB 'Member 2 branch: snake', 0
SNK_Msg2        DB 'Press [SPACE] to add +10 test score', 0
SNK_Msg3        DB 'Press [ESC]   to end game & return to Menu', 0
SNK_ScoreLbl    DB 'SCORE: ', 0

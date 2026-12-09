; ============================================================================
; src\brk_data.inc - Breakout Game Data (Prefix: BRK_) - Member 3
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
;       Prefix EVERY symbol with BRK_ to avoid collisions.
; ============================================================================

BRK_Score       DW 0

; TODO (Member 3): Add paddle X/width, ball X/Y/VX/VY, lives, and brick grid
;                  array variables here.

BRK_Title       DB '  B R E A K O U T   (STARTER STUB)  ', 0
BRK_Msg1        DB 'Member 3 branch: breakout', 0
BRK_Msg2        DB 'Press [SPACE] to add +10 test score', 0
BRK_Msg3        DB 'Press [ESC]   to end game & return to Menu', 0
BRK_ScoreLbl    DB 'SCORE: ', 0

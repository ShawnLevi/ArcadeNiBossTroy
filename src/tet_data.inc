; ============================================================================
; src\tet_data.inc - Tetris Game Data (Prefix: TET_) - Member 4 (+ optional 5)
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
;       Prefix EVERY symbol with TET_ to avoid collisions.
;
; Design Note:
;   - Use a 10x20 byte board array (TET_Board DB 200 DUP(0)).
;   - Use a 28-word lookup table (7 pieces x 4 rotations as 16-bit 4x4
;     bitmasks) so rotation is just (TET_Rot + 1) AND 3 - no runtime matrix
;     rotation math or wall-kicks needed.
; ============================================================================

TET_Score       DW 0

; TODO (Member 4): Add TET_Board (200 bytes), 28-word TET_Shapes bitmask table,
;                  active piece (type, rot, x, y), gravity counter, and lines.

TET_Title       DB '  T E T R I S   (STARTER STUB)  ', 0
TET_Msg1        DB 'Member 4 branch: tetris', 0
TET_Msg2        DB 'Press [SPACE] to add +10 test score', 0
TET_Msg3        DB 'Press [ESC]   to end game & return to Menu', 0
TET_ScoreLbl    DB 'SCORE: ', 0

; ======================================================================
; File   : src\brk_data.inc
; Owner  : Jhaztene Monte
; Branch : breakout
; Breakout strings and state (paddle, ball, bricks, lives, colour table).
; ======================================================================

m_break   db 'BREAKOUT',0
m_lives   db 'LIVES',0
m_help2   db 'A/D move  SPACE launch  P  Esc',0

; ---- breakout state --------------------------------------------------------
bpx     db 31
bbx     db 0
bby     db 0
bdx     db 1
bdy     db 0FFh
bnx     db 0
bny     db 0
bserve  db 1
blives  db 3
blevel  db 1
bdelay  db 2
bcnt    db 0
bscore  dw 0
bleft   dw 75
bdxtab  db -2,-2,-1,-1,0,1,1,2,2
battr   db 0Ch,0Eh,0Ah,0Bh,0Dh
bricks db 75 dup(0)

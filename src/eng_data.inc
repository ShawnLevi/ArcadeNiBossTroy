; ============================================================================
; src\eng_data.inc - Shared Engine Constants & Variables (Prefix: ENG_)
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
; ============================================================================

; Video constants
ENG_VRAM        EQU 0B800h
ENG_COLS        EQU 80
ENG_ROWS        EQU 25

; Common keyboard codes
ENG_KEY_ESC     EQU 1Bh
ENG_KEY_ENTER   EQU 0Dh
ENG_KEY_SPACE   EQU 20h
ENG_SCAN_UP     EQU 48h
ENG_SCAN_DOWN   EQU 50h
ENG_SCAN_LEFT   EQU 4Bh
ENG_SCAN_RGHT   EQU 4Dh

; CP437 box-drawing & arcade block characters
ENG_CH_BLOCK    EQU 0DBh        ; Solid full block
ENG_CH_SQ       EQU 0FEh        ; Centered square block
ENG_CH_SHADE1   EQU 0B0h        ; Light shade
ENG_CH_SHADE2   EQU 0B1h        ; Medium shade
ENG_CH_SHADE3   EQU 0B2h        ; Dark shade
ENG_CH_TL       EQU 0C9h        ; Double top-left corner
ENG_CH_TR       EQU 0BBh        ; Double top-right corner
ENG_CH_BL       EQU 0C8h        ; Double bottom-left corner
ENG_CH_BR       EQU 0BCh        ; Double bottom-right corner
ENG_CH_H        EQU 0CDh        ; Double horizontal line
ENG_CH_V        EQU 0BAh        ; Double vertical line

; Standard VGA color attributes (Background << 4 | Foreground)
ENG_COL_NORM    EQU 07h         ; Light gray on black
ENG_COL_DARK    EQU 08h         ; Dark gray on black
ENG_COL_BLUE    EQU 09h         ; Bright blue on black
ENG_COL_GREEN   EQU 0Ah         ; Bright green on black
ENG_COL_CYAN    EQU 0Bh         ; Bright cyan on black
ENG_COL_RED     EQU 0Ch         ; Bright red on black
ENG_COL_MAG     EQU 0Dh         ; Bright magenta on black
ENG_COL_YEL     EQU 0Eh         ; Yellow on black
ENG_COL_WHITE   EQU 0Fh         ; Bright white on black

; Blinking VGA attributes (Bit 7 = 1, enabled via INT 10h AX=1003h BL=01h)
ENG_COL_BLGRN   EQU 8Ah         ; Blinking bright green on black
ENG_COL_BLCYN   EQU 8Bh         ; Blinking bright cyan on black
ENG_COL_BLRED   EQU 8Ch         ; Blinking bright red on black
ENG_COL_BLMAG   EQU 8Dh         ; Blinking bright magenta on black
ENG_COL_BLYEL   EQU 8Eh         ; Blinking yellow on black
ENG_COL_BLWHT   EQU 8Fh         ; Blinking bright white on black

; Engine state & scratch variables
ENG_RandSeed    DW 0ACE1h
ENG_BoxLeft     DB 0
ENG_BoxTop      DB 0
ENG_BoxRight    DB 0
ENG_BoxBot      DB 0

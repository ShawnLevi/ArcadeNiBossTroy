; ============================================================================
; ARCADE NI BOSS TROY - Main Entry Point
; Team Bomba | 80x25 Text-Mode Retro Mini-Arcade (16-bit DOS: MASM / TASM)
; ============================================================================
; Architecture:
;   Single-pass INCLUDE system. Only MAIN.ASM declares .MODEL, .STACK,
;   .DATA, .CODE, and END MAIN.
;
; Module Prefixes (strictly enforced to prevent label collisions):
;   ENG_  src\eng_*.inc  Shared video, input, timer, RNG, and sound engine
;   SNK_  src\snk_*.inc  Snake game (Member 2)
;   BRK_  src\brk_*.inc  Breakout game (Member 3)
;   TET_  src\tet_*.inc  Tetris game (Member 4)
;   MNU_  src\mnu_*.inc  Arcade menu, high scores, and Game Over UI (Member 1)
;
; Note: Game code files are included before mnu_code.inc so all game entry
;       points (SNK_Play, BRK_Play, TET_Play) are already defined for 1-pass
;       TASM compatibility.
; ============================================================================

.MODEL SMALL
.STACK 200h

.DATA
    INCLUDE src\eng_data.inc
    INCLUDE src\snk_data.inc
    INCLUDE src\brk_data.inc
    INCLUDE src\tet_data.inc
    INCLUDE src\mnu_data.inc

.CODE
    INCLUDE src\eng_code.inc
    INCLUDE src\snk_code.inc
    INCLUDE src\brk_code.inc
    INCLUDE src\tet_code.inc
    INCLUDE src\mnu_code.inc

MAIN PROC
    MOV AX, @DATA
    MOV DS, AX

    CALL ENG_InitVideo
    CALL MNU_Run
    CALL ENG_RestoreVideo

    MOV AX, 4C00h
    INT 21h
MAIN ENDP

END MAIN

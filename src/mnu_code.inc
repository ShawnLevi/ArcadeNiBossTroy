; ============================================================================
; src\mnu_code.inc - Arcade Main Menu & Game Over UI (Prefix: MNU_)
; ============================================================================
; Depends on: ENG_* routines and SNK_Play / BRK_Play / TET_Play.
; All helper routines are defined before MNU_Run for 1-pass TASM safety.
; ============================================================================

; ----------------------------------------------------------------------------
; MNU_DrawItem
;   Draws one menu option row, highlighting it with blinking arrows if active.
;   Input:  AL = item index (0..3)
;           DH = screen row (9, 11, 13, or 15)
;           SI = offset of item text string
; ----------------------------------------------------------------------------
MNU_DrawItem PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    CMP AL, MNU_Selected
    JE MNU_DI_Sel

    ; Unselected item: clear row bar to black, draw normal text
    PUSH AX
    MOV DL, 6
    MOV CL, 40
    MOV CH, 1
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_FillRect
    POP AX

    MOV DL, 10
    MOV BL, ENG_COL_WHITE
    CMP AL, 3
    JNE MNU_DI_DrawNorm
    MOV BL, ENG_COL_RED         ; Exit option tinted light red
MNU_DI_DrawNorm:
    CALL ENG_DrawText
    JMP MNU_DI_Done

MNU_DI_Sel:
    ; Selected item: blue highlight bar + blinking yellow arrows
    MOV DL, 6
    MOV CL, 40
    MOV CH, 1
    MOV AL, ' '
    MOV BL, 1Fh                 ; Bright white on blue
    CALL ENG_FillRect

    ; Left blinking arrow (9Eh = blinking yellow on blue)
    MOV DL, 7
    MOV AL, '>'
    MOV BL, 9Eh
    CALL ENG_PutChar

    ; Right blinking arrow
    MOV DL, 44
    MOV AL, '<'
    MOV BL, 9Eh
    CALL ENG_PutChar

    ; Highlighted text (1Eh = yellow on blue)
    MOV DL, 10
    MOV BL, 1Eh
    CALL ENG_DrawText

MNU_DI_Done:
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
MNU_DrawItem ENDP

; ----------------------------------------------------------------------------
; MNU_DrawItems
;   Redraws all 4 selectable menu rows (flicker-free partial update).
; ----------------------------------------------------------------------------
MNU_DrawItems PROC
    PUSH AX
    PUSH DX
    PUSH SI

    MOV AL, 0
    MOV DH, 9
    MOV SI, OFFSET MNU_Opt0
    CALL MNU_DrawItem

    MOV AL, 1
    MOV DH, 11
    MOV SI, OFFSET MNU_Opt1
    CALL MNU_DrawItem

    MOV AL, 2
    MOV DH, 13
    MOV SI, OFFSET MNU_Opt2
    CALL MNU_DrawItem

    MOV AL, 3
    MOV DH, 15
    MOV SI, OFFSET MNU_Opt3
    CALL MNU_DrawItem

    POP SI
    POP DX
    POP AX
    RET
MNU_DrawItems ENDP

; ----------------------------------------------------------------------------
; MNU_DrawScreen
;   Draws the complete colored & blinking 80x25 Arcade Main Menu screen.
; ----------------------------------------------------------------------------
MNU_DrawScreen PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    ; Outer cabinet border (80x25)
    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, ENG_COL_CYAN
    CALL ENG_DrawBox

    ; Top marquee box
    MOV DL, 6
    MOV DH, 1
    MOV CL, 68
    MOV CH, 5
    MOV BL, ENG_COL_MAG
    CALL ENG_DrawBox

    MOV DL, 16
    MOV DH, 2
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_BannerTitle
    CALL ENG_DrawText

    MOV DL, 16
    MOV DH, 3
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET MNU_BannerSub
    CALL ENG_DrawText

    ; Blinking yellow arcade prompt (8Eh)
    MOV DL, 18
    MOV DH, 4
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET MNU_BannerBlink
    CALL ENG_DrawText

    ; Left panel: Game selection box
    MOV DL, 4
    MOV DH, 7
    MOV CL, 44
    MOV CH, 13
    MOV BL, ENG_COL_BLUE
    CALL ENG_DrawBox

    MOV DL, 17
    MOV DH, 7
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET MNU_MenuTitle
    CALL ENG_DrawText

    CALL MNU_DrawItems

    MOV DL, 11
    MOV DH, 18
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_MenuHint
    CALL ENG_DrawText

    ; Right panel: High scores & cabinet status
    MOV DL, 50
    MOV DH, 7
    MOV CL, 26
    MOV CH, 13
    MOV BL, ENG_COL_GREEN
    CALL ENG_DrawBox

    MOV DL, 54
    MOV DH, 7
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_ScoreTitle
    CALL ENG_DrawText

    ; Snake high score
    MOV DL, 53
    MOV DH, 9
    MOV BL, ENG_COL_GREEN
    MOV SI, OFFSET MNU_LblSnake
    CALL ENG_DrawText
    MOV AX, MNU_HighScores
    MOV DL, 65
    MOV DH, 9
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    ; Breakout high score
    MOV DL, 53
    MOV DH, 11
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET MNU_LblBreak
    CALL ENG_DrawText
    MOV AX, MNU_HighScores + 2
    MOV DL, 65
    MOV DH, 11
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    ; Tetris high score
    MOV DL, 53
    MOV DH, 13
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET MNU_LblTetris
    CALL ENG_DrawText
    MOV AX, MNU_HighScores + 4
    MOV DL, 65
    MOV DH, 13
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    ; Divider & cabinet info
    MOV DL, 52
    MOV DH, 15
    MOV BL, ENG_COL_DARK
    MOV SI, OFFSET MNU_ScoreDiv
    CALL ENG_DrawText

    MOV DL, 53
    MOV DH, 16
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_InfoMode
    CALL ENG_DrawText

    MOV DL, 53
    MOV DH, 17
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_InfoBlink1
    CALL ENG_DrawText

    MOV DL, 62
    MOV DH, 17
    MOV BL, ENG_COL_BLGRN       ; Blinking bright green
    MOV SI, OFFSET MNU_InfoBlink2
    CALL ENG_DrawText

    MOV DL, 53
    MOV DH, 18
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_InfoTeam
    CALL ENG_DrawText

    ; Bottom controls bar
    MOV DL, 4
    MOV DH, 21
    MOV CL, 72
    MOV CH, 3
    MOV BL, ENG_COL_DARK
    CALL ENG_DrawBox

    MOV DL, 7
    MOV DH, 22
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_Footer
    CALL ENG_DrawText

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
MNU_DrawScreen ENDP

; ----------------------------------------------------------------------------
; MNU_GameOver
;   Updates high score table and shows the blinking Game Over screen.
;   Input:  AX = final score returned by the game
;           BL = game index (0=Snake, 1=Breakout, 2=Tetris)
; ----------------------------------------------------------------------------
MNU_GameOver PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV MNU_LastScore, AX
    MOV MNU_CurGame, BL
    MOV MNU_IsNewHigh, 0

    ; Compute byte offset into MNU_HighScores word array: SI = BL * 2
    XOR BH, BH
    MOV SI, BX
    SHL SI, 1

    ; Check if new high score (score > 0 AND score > old high)
    CMP AX, 0
    JE MNU_GO_NoNew
    MOV BX, OFFSET MNU_HighScores
    CMP AX, [BX+SI]
    JBE MNU_GO_NoNew
    MOV [BX+SI], AX
    MOV MNU_IsNewHigh, 1
MNU_GO_NoNew:

    ; Clear screen and draw red Game Over frame
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, 04h                 ; Dark red outer border
    CALL ENG_DrawBox

    MOV DL, 18
    MOV DH, 6
    MOV CL, 44
    MOV CH, 13
    MOV BL, ENG_COL_RED         ; Bright red modal box
    CALL ENG_DrawBox

    ; Blinking bright red GAME OVER banner (8Ch)
    MOV DL, 25
    MOV DH, 8
    MOV BL, ENG_COL_BLRED
    MOV SI, OFFSET MNU_GoTitle
    CALL ENG_DrawText

    ; Game name label + value
    MOV DL, 24
    MOV DH, 10
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_GoGameLbl
    CALL ENG_DrawText

    MOV AL, MNU_CurGame
    CMP AL, 0
    JE MNU_GO_Name0
    CMP AL, 1
    JE MNU_GO_Name1
    MOV SI, OFFSET MNU_NameTetris
    JMP MNU_GO_DrawName
MNU_GO_Name0:
    MOV SI, OFFSET MNU_NameSnake
    JMP MNU_GO_DrawName
MNU_GO_Name1:
    MOV SI, OFFSET MNU_NameBreak
MNU_GO_DrawName:
    MOV DL, 38
    MOV DH, 10
    MOV BL, ENG_COL_CYAN
    CALL ENG_DrawText

    ; Final score
    MOV DL, 24
    MOV DH, 11
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_GoScoreLbl
    CALL ENG_DrawText

    MOV AX, MNU_LastScore
    MOV DL, 38
    MOV DH, 11
    MOV BL, ENG_COL_YEL
    CALL ENG_PrintNum

    ; High score
    MOV DL, 24
    MOV DH, 12
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_GoHighLbl
    CALL ENG_DrawText

    XOR BH, BH
    MOV BL, MNU_CurGame
    MOV SI, BX
    SHL SI, 1
    MOV BX, OFFSET MNU_HighScores
    MOV AX, [BX+SI]
    MOV DL, 38
    MOV DH, 12
    MOV BL, ENG_COL_GREEN
    CALL ENG_PrintNum

    ; Optional blinking NEW HIGH SCORE badge + sound cue
    CMP MNU_IsNewHigh, 1
    JNE MNU_GO_SadTone

    MOV DL, 27
    MOV DH, 14
    MOV BL, ENG_COL_BLYEL       ; Blinking yellow
    MOV SI, OFFSET MNU_GoNewHigh
    CALL ENG_DrawText

    ; Ascending victory chime
    MOV AX, 2280
    MOV CX, 70
    CALL ENG_Beep
    MOV AX, 1810
    MOV CX, 70
    CALL ENG_Beep
    MOV AX, 1520
    MOV CX, 120
    CALL ENG_Beep
    JMP MNU_GO_Prompt

MNU_GO_SadTone:
    ; Descending retro Game Over tones
    MOV AX, 2280
    MOV CX, 90
    CALL ENG_Beep
    MOV AX, 3044
    MOV CX, 100
    CALL ENG_Beep
    MOV AX, 4063
    MOV CX, 150
    CALL ENG_Beep

MNU_GO_Prompt:
    ; Blinking white return prompt (8Fh)
    MOV DL, 24
    MOV DH, 16
    MOV BL, ENG_COL_BLWHT
    MOV SI, OFFSET MNU_GoPrompt
    CALL ENG_DrawText

    ; Flush stale gameplay keypresses before waiting
    CALL ENG_FlushKeys
    MOV AX, 250
    CALL ENG_Delay
    CALL ENG_FlushKeys
    CALL ENG_WaitKey

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
MNU_GameOver ENDP

; ----------------------------------------------------------------------------
; MNU_Run
;   Main arcade launcher loop. Handles menu navigation, launches the chosen
;   game (SNK_Play / BRK_Play / TET_Play), displays Game Over, and loops
;   until the player chooses Exit or presses ESC.
; ----------------------------------------------------------------------------
MNU_Run PROC
    PUSH AX
    PUSH BX
    PUSH CX

    MOV MNU_Selected, 0

MNU_RedrawAll:
    CALL MNU_DrawScreen
    CALL ENG_FlushKeys

MNU_InputLoop:
    CALL ENG_WaitKey            ; AH = scan code, AL = ASCII

    ; ESC -> Exit arcade
    CMP AL, ENG_KEY_ESC
    JNE MNU_ChkUp
    JMP MNU_Exit

MNU_ChkUp:
    CMP AH, ENG_SCAN_UP
    JE MNU_DoUp
    CMP AL, 'w'
    JE MNU_DoUp
    CMP AL, 'W'
    JE MNU_DoUp
    JMP MNU_ChkDown

MNU_DoUp:
    CMP MNU_Selected, 0
    JE MNU_WrapBot
    DEC MNU_Selected
    JMP MNU_MoveDone
MNU_WrapBot:
    MOV MNU_Selected, 3
    JMP MNU_MoveDone

MNU_ChkDown:
    CMP AH, ENG_SCAN_DOWN
    JE MNU_DoDown
    CMP AL, 's'
    JE MNU_DoDown
    CMP AL, 'S'
    JE MNU_DoDown
    JMP MNU_ChkQuick

MNU_DoDown:
    CMP MNU_Selected, 3
    JE MNU_WrapTop
    INC MNU_Selected
    JMP MNU_MoveDone
MNU_WrapTop:
    MOV MNU_Selected, 0

MNU_MoveDone:
    CALL MNU_DrawItems
    MOV AX, 1800
    MOV CX, 25
    CALL ENG_Beep
    JMP MNU_InputLoop

MNU_ChkQuick:
    CMP AL, '1'
    JE MNU_Quick1
    CMP AL, '2'
    JE MNU_Quick2
    CMP AL, '3'
    JE MNU_Quick3
    CMP AL, '4'
    JE MNU_Quick4
    JMP MNU_ChkEnter

MNU_Quick1:
    MOV MNU_Selected, 0
    JMP MNU_Launch
MNU_Quick2:
    MOV MNU_Selected, 1
    JMP MNU_Launch
MNU_Quick3:
    MOV MNU_Selected, 2
    JMP MNU_Launch
MNU_Quick4:
    MOV MNU_Selected, 3
    JMP MNU_Launch

MNU_ChkEnter:
    CMP AL, ENG_KEY_ENTER
    JE MNU_Launch
    CMP AL, ENG_KEY_SPACE
    JE MNU_Launch
    JMP MNU_InputLoop

MNU_Launch:
    MOV AX, 1400
    MOV CX, 45
    CALL ENG_Beep

    MOV AL, MNU_Selected
    CMP AL, 0
    JE MNU_PlaySnake
    CMP AL, 1
    JE MNU_PlayBreak
    CMP AL, 2
    JE MNU_PlayTetris
    JMP MNU_Exit

MNU_PlaySnake:
    CALL SNK_Play               ; Returns score in AX
    MOV BL, 0
    CALL MNU_GameOver
    JMP MNU_RedrawAll

MNU_PlayBreak:
    CALL BRK_Play               ; Returns score in AX
    MOV BL, 1
    CALL MNU_GameOver
    JMP MNU_RedrawAll

MNU_PlayTetris:
    CALL TET_Play               ; Returns score in AX
    MOV BL, 2
    CALL MNU_GameOver
    JMP MNU_RedrawAll

MNU_Exit:
    MOV AX, 3200
    MOV CX, 60
    CALL ENG_Beep

    POP CX
    POP BX
    POP AX
    RET
MNU_Run ENDP

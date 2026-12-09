; ============================================================================
; src\mnu_code.inc - Stylized 8-Bit Arcade Menu & Game Over (Prefix: MNU_)
; ============================================================================
; Features:
;   - Chunky 8-bit CP437 half-block pixel-art logo ("BOSS TROY" & "GAME OVER")
;   - Non-blocking attract mode with chasing neon marquee lights
;   - Live 8-bit mini pixel-art preview card for each menu option
;   - Startup 8-bit coin-in chiptune + hardware blinking text & arrows
; All helper procedures are defined before MNU_Run for 1-pass TASM safety.
; ============================================================================

; ----------------------------------------------------------------------------
; MNU_DrawArt
;   Draws a null-terminated pixel-art string at (DL, DH) with color BL.
;   Translates: '#' -> 0DBh, '^' -> 0DFh, '_' -> 0DCh, '.' -> 0B1h
;   Input:  DL = col, DH = row, BL = color attribute, SI = string offset
; ----------------------------------------------------------------------------
MNU_DrawArt PROC
    PUSH AX
    PUSH DX
    PUSH SI

MNU_DA_Loop:
    MOV AL, BYTE PTR [SI]
    CMP AL, 0
    JE MNU_DA_Done

    CMP AL, '#'
    JNE MNU_DA_ChkTop
    MOV AL, ENG_CH_BLOCK
    JMP MNU_DA_Put
MNU_DA_ChkTop:
    CMP AL, '^'
    JNE MNU_DA_ChkBot
    MOV AL, 0DFh                ; Top half block
    JMP MNU_DA_Put
MNU_DA_ChkBot:
    CMP AL, '_'
    JNE MNU_DA_ChkShd
    MOV AL, 0DCh                ; Bottom half block
    JMP MNU_DA_Put
MNU_DA_ChkShd:
    CMP AL, '.'
    JNE MNU_DA_Put
    MOV AL, ENG_CH_SHADE2       ; Medium shade block

MNU_DA_Put:
    CALL ENG_PutChar
    INC SI
    INC DL
    CMP DL, ENG_COLS
    JB MNU_DA_Loop

MNU_DA_Done:
    POP SI
    POP DX
    POP AX
    RET
MNU_DrawArt ENDP

; ----------------------------------------------------------------------------
; MNU_BootTune
;   Plays a retro 4-note 8-bit arcade coin-in startup arpeggio.
; ----------------------------------------------------------------------------
MNU_BootTune PROC
    PUSH AX
    PUSH CX

    MOV AX, 2280                ; C5
    MOV CX, 45
    CALL ENG_Beep
    MOV AX, 1810                ; E5
    MOV CX, 45
    CALL ENG_Beep
    MOV AX, 1520                ; G5
    MOV CX, 45
    CALL ENG_Beep
    MOV AX, 1140                ; C6
    MOV CX, 90
    CALL ENG_Beep

    POP CX
    POP AX
    RET
MNU_BootTune ENDP

; ----------------------------------------------------------------------------
; MNU_DrawLights
;   Animates chasing neon marquee bulbs along top/bottom of the logo box.
;   Uses MNU_AnimPhase (0..2) to cycle Yellow / Cyan / Red bulbs.
; ----------------------------------------------------------------------------
MNU_DrawLights PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX

    MOV CL, MNU_AnimPhase       ; Color phase counter (0..2)
    MOV DL, 5                   ; Start at col 5, step +4 up to col 73

MNU_DL_Loop:
    ; Skip center title labels so bulbs frame them cleanly
    CMP DL, 29
    JB MNU_DL_PickCol
    CMP DL, 50
    JBE MNU_DL_Next

MNU_DL_PickCol:
    MOV BL, ENG_COL_YEL
    CMP CL, 0
    JE MNU_DL_Draw
    MOV BL, ENG_COL_CYAN
    CMP CL, 1
    JE MNU_DL_Draw
    MOV BL, ENG_COL_RED

MNU_DL_Draw:
    MOV AL, ENG_CH_SQ           ; Bulb glyph (0FEh)
    MOV DH, 1                   ; Top marquee border
    CALL ENG_PutChar
    MOV DH, 6                   ; Bottom marquee border
    CALL ENG_PutChar

MNU_DL_Next:
    INC CL
    CMP CL, 3
    JB MNU_DL_Step
    XOR CL, CL
MNU_DL_Step:
    ADD DL, 4
    CMP DL, 74
    JBE MNU_DL_Loop

    POP DX
    POP CX
    POP BX
    POP AX
    RET
MNU_DrawLights ENDP

; ----------------------------------------------------------------------------
; MNU_DrawPreview
;   Draws the 4-row 8-bit mini pixel-art preview for MNU_Selected.
; ----------------------------------------------------------------------------
MNU_DrawPreview PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; Clear preview area (cols 49..74, rows 9..12)
    MOV DL, 49
    MOV DH, 9
    MOV CL, 26
    MOV CH, 4
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_FillRect

    MOV AL, MNU_Selected
    CMP AL, 0
    JE MNU_DP_Snake
    CMP AL, 1
    JE MNU_DP_Break
    CMP AL, 2
    JNE MNU_DP_GoExit
    JMP MNU_DP_Tetris
MNU_DP_GoExit:
    JMP MNU_DP_Exit

MNU_DP_Snake:
    MOV DL, 52
    MOV BL, ENG_COL_GREEN
    MOV DH, 9
    MOV SI, OFFSET MNU_PrevSnk1
    CALL MNU_DrawArt
    MOV DH, 10
    MOV SI, OFFSET MNU_PrevSnk2
    CALL MNU_DrawArt
    MOV DH, 11
    MOV SI, OFFSET MNU_PrevSnk3
    CALL MNU_DrawArt
    MOV DH, 12
    MOV SI, OFFSET MNU_PrevSnk4
    CALL MNU_DrawArt
    ; Blinking red apple!
    MOV DL, 66
    MOV DH, 10
    MOV AL, ENG_CH_SQ
    MOV BL, ENG_COL_BLRED
    CALL ENG_PutChar
    JMP MNU_DP_Done

MNU_DP_Break:
    MOV DL, 52
    MOV DH, 9
    MOV BL, ENG_COL_RED
    MOV SI, OFFSET MNU_PrevBrk1
    CALL MNU_DrawArt
    MOV DH, 10
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_PrevBrk2
    CALL MNU_DrawArt
    MOV DH, 11
    MOV BL, ENG_COL_BLWHT       ; Blinking white ball!
    MOV SI, OFFSET MNU_PrevBrk3
    CALL MNU_DrawArt
    MOV DH, 12
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET MNU_PrevBrk4
    CALL MNU_DrawArt
    JMP MNU_DP_Done

MNU_DP_Tetris:
    MOV DL, 52
    MOV DH, 9
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_PrevTet1
    CALL MNU_DrawArt
    MOV DH, 10
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET MNU_PrevTet2
    CALL MNU_DrawArt
    MOV DH, 11
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET MNU_PrevTet3
    CALL MNU_DrawArt
    MOV DH, 12
    MOV BL, ENG_COL_GREEN
    MOV SI, OFFSET MNU_PrevTet4
    CALL MNU_DrawArt
    JMP MNU_DP_Done

MNU_DP_Exit:
    MOV DL, 52
    MOV DH, 9
    MOV BL, ENG_COL_RED
    MOV SI, OFFSET MNU_PrevExt1
    CALL MNU_DrawArt
    MOV DH, 10
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_PrevExt2
    CALL MNU_DrawArt
    MOV DH, 11
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_PrevExt3
    CALL MNU_DrawArt
    MOV DH, 12
    MOV BL, ENG_COL_RED
    MOV SI, OFFSET MNU_PrevExt4
    CALL MNU_DrawArt

MNU_DP_Done:
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
MNU_DrawPreview ENDP

; ----------------------------------------------------------------------------
; MNU_DrawItem
;   Draws one menu option row, highlighting it with blinking arrows if active.
;   Input:  AL = item index (0..3), DH = screen row, SI = text offset
; ----------------------------------------------------------------------------
MNU_DrawItem PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    CMP AL, MNU_Selected
    JE MNU_DI_Sel

    PUSH AX
    MOV DL, 5
    MOV CL, 38
    MOV CH, 1
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_FillRect
    POP AX

    MOV DL, 8
    MOV BL, ENG_COL_WHITE
    CMP AL, 3
    JNE MNU_DI_DrawNorm
    MOV BL, ENG_COL_RED
MNU_DI_DrawNorm:
    CALL ENG_DrawText
    JMP MNU_DI_Done

MNU_DI_Sel:
    MOV DL, 5
    MOV CL, 38
    MOV CH, 1
    MOV AL, ' '
    MOV BL, 1Fh                 ; Bright white on blue bar
    CALL ENG_FillRect

    MOV DL, 6
    MOV AL, '>'
    MOV BL, 9Eh                 ; Blinking yellow on blue
    CALL ENG_PutChar

    MOV DL, 41
    MOV AL, '<'
    MOV BL, 9Eh
    CALL ENG_PutChar

    MOV DL, 8
    MOV BL, 1Eh                 ; Yellow on blue text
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
;   Redraws all 4 menu rows and updates the live 8-bit preview card.
; ----------------------------------------------------------------------------
MNU_DrawItems PROC
    PUSH AX
    PUSH DX
    PUSH SI

    MOV AL, 0
    MOV DH, 10
    MOV SI, OFFSET MNU_Opt0
    CALL MNU_DrawItem

    MOV AL, 1
    MOV DH, 12
    MOV SI, OFFSET MNU_Opt1
    CALL MNU_DrawItem

    MOV AL, 2
    MOV DH, 14
    MOV SI, OFFSET MNU_Opt2
    CALL MNU_DrawItem

    MOV AL, 3
    MOV DH, 16
    MOV SI, OFFSET MNU_Opt3
    CALL MNU_DrawItem

    CALL MNU_DrawPreview

    POP SI
    POP DX
    POP AX
    RET
MNU_DrawItems ENDP

; ----------------------------------------------------------------------------
; MNU_DrawScreen
;   Draws the complete stylized 8-bit arcade cabinet menu screen.
; ----------------------------------------------------------------------------
MNU_DrawScreen PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    ; Outer cabinet double-border
    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, ENG_COL_CYAN
    CALL ENG_DrawBox

    ; Textured 8-bit side cabinet strips (cols 1 and 78)
    MOV DL, 1
    MOV DH, 1
    MOV CL, 1
    MOV CH, 23
    MOV AL, ENG_CH_SHADE1
    MOV BL, 01h                 ; Dark blue bezel texture
    CALL ENG_FillRect

    MOV DL, 78
    MOV DH, 1
    MOV CL, 1
    MOV CH, 23
    MOV AL, ENG_CH_SHADE1
    MOV BL, 01h
    CALL ENG_FillRect

    ; Top neon marquee box
    MOV DL, 3
    MOV DH, 1
    MOV CL, 74
    MOV CH, 6
    MOV BL, ENG_COL_MAG
    CALL ENG_DrawBox

    MOV DL, 32
    MOV DH, 1
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET MNU_MarqTop
    CALL ENG_DrawText

    MOV DL, 30
    MOV DH, 6
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET MNU_MarqBot
    CALL ENG_DrawText

    ; 3-row neon gradient 8-bit pixel-art logo ("BOSS TROY")
    MOV DL, 19
    MOV DH, 2
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_Logo1
    CALL MNU_DrawArt

    MOV DL, 19
    MOV DH, 3
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET MNU_Logo2
    CALL MNU_DrawArt

    MOV DL, 19
    MOV DH, 4
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET MNU_Logo3
    CALL MNU_DrawArt

    ; Blinking yellow INSERT COIN banner (8Eh)
    MOV DL, 18
    MOV DH, 5
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET MNU_BannerBlink
    CALL ENG_DrawText

    CALL MNU_DrawLights

    ; Left panel: 1P Game Select
    MOV DL, 3
    MOV DH, 8
    MOV CL, 42
    MOV CH, 12
    MOV BL, ENG_COL_BLUE
    CALL ENG_DrawBox

    MOV DL, 14
    MOV DH, 8
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET MNU_MenuTitle
    CALL ENG_DrawText

    MOV DL, 11
    MOV DH, 18
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_MenuHint
    CALL ENG_DrawText

    ; Right panel: Live 8-Bit Preview + High Scores
    MOV DL, 47
    MOV DH, 8
    MOV CL, 30
    MOV CH, 12
    MOV BL, ENG_COL_GREEN
    CALL ENG_DrawBox

    MOV DL, 53
    MOV DH, 8
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_PrevTitle
    CALL ENG_DrawText

    ; Draw menu rows & active preview card
    CALL MNU_DrawItems

    ; Divider & high score table inside right panel
    MOV DL, 49
    MOV DH, 14
    MOV BL, ENG_COL_DARK
    MOV SI, OFFSET MNU_ScoreDiv
    CALL ENG_DrawText

    MOV DL, 49
    MOV DH, 15
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET MNU_ScoreHdr
    CALL ENG_DrawText

    MOV DL, 67
    MOV DH, 15
    MOV BL, ENG_COL_BLGRN       ; Blinking green status badge
    MOV SI, OFFSET MNU_BlinkTag
    CALL ENG_DrawText

    ; Snake high score
    MOV DL, 49
    MOV DH, 16
    MOV BL, ENG_COL_GREEN
    MOV SI, OFFSET MNU_LblSnake
    CALL ENG_DrawText
    MOV AX, MNU_HighScores
    MOV DL, 61
    MOV DH, 16
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    ; Breakout high score
    MOV DL, 49
    MOV DH, 17
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET MNU_LblBreak
    CALL ENG_DrawText
    MOV AX, MNU_HighScores + 2
    MOV DL, 61
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    ; Tetris high score
    MOV DL, 49
    MOV DH, 18
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET MNU_LblTetris
    CALL ENG_DrawText
    MOV AX, MNU_HighScores + 4
    MOV DL, 61
    MOV DH, 18
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    ; Bottom arcade console bar
    MOV DL, 3
    MOV DH, 21
    MOV CL, 74
    MOV CH, 3
    MOV BL, ENG_COL_DARK
    CALL ENG_DrawBox

    MOV DL, 9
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
;   Updates high scores and displays the chunky blinking 8-bit Game Over UI.
;   Input:  AX = final score, BL = game index (0=Snake, 1=Breakout, 2=Tetris)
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

    XOR BH, BH
    MOV SI, BX
    SHL SI, 1

    CMP AX, 0
    JE MNU_GO_NoNew
    MOV BX, OFFSET MNU_HighScores
    CMP AX, [BX+SI]
    JBE MNU_GO_NoNew
    MOV [BX+SI], AX
    MOV MNU_IsNewHigh, 1
MNU_GO_NoNew:

    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    ; Dark red outer frame + textured side strips
    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, 04h
    CALL ENG_DrawBox

    MOV DL, 1
    MOV DH, 1
    MOV CL, 1
    MOV CH, 23
    MOV AL, ENG_CH_SHADE1
    MOV BL, 04h
    CALL ENG_FillRect

    MOV DL, 78
    MOV DH, 1
    MOV CL, 1
    MOV CH, 23
    MOV AL, ENG_CH_SHADE1
    MOV BL, 04h
    CALL ENG_FillRect

    ; Centered Game Over modal box
    MOV DL, 13
    MOV DH, 4
    MOV CL, 54
    MOV CH, 17
    MOV BL, ENG_COL_RED
    CALL ENG_DrawBox

    ; Chunky 3-row blinking red "GAME OVER" pixel art (8Ch)
    MOV DL, 19
    MOV BL, ENG_COL_BLRED
    MOV DH, 6
    MOV SI, OFFSET MNU_GoArt1
    CALL MNU_DrawArt
    MOV DH, 7
    MOV SI, OFFSET MNU_GoArt2
    CALL MNU_DrawArt
    MOV DH, 8
    MOV SI, OFFSET MNU_GoArt3
    CALL MNU_DrawArt

    ; Game name
    MOV DL, 26
    MOV DH, 11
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
    MOV DL, 40
    MOV DH, 11
    MOV BL, ENG_COL_CYAN
    CALL ENG_DrawText

    ; Final score
    MOV DL, 26
    MOV DH, 12
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_GoScoreLbl
    CALL ENG_DrawText

    MOV AX, MNU_LastScore
    MOV DL, 40
    MOV DH, 12
    MOV BL, ENG_COL_YEL
    CALL ENG_PrintNum

    ; High score
    MOV DL, 26
    MOV DH, 13
    MOV BL, ENG_COL_NORM
    MOV SI, OFFSET MNU_GoHighLbl
    CALL ENG_DrawText

    XOR BH, BH
    MOV BL, MNU_CurGame
    MOV SI, BX
    SHL SI, 1
    MOV BX, OFFSET MNU_HighScores
    MOV AX, [BX+SI]
    MOV DL, 40
    MOV DH, 13
    MOV BL, ENG_COL_GREEN
    CALL ENG_PrintNum

    ; New high score badge + sound effect
    CMP MNU_IsNewHigh, 1
    JNE MNU_GO_SadTone

    MOV DL, 27
    MOV DH, 15
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET MNU_GoNewHigh
    CALL ENG_DrawText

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
    MOV DL, 26
    MOV DH, 18
    MOV BL, ENG_COL_BLWHT
    MOV SI, OFFSET MNU_GoPrompt
    CALL ENG_DrawText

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
;   Main arcade launcher with non-blocking attract-mode marquee animation.
; ----------------------------------------------------------------------------
MNU_Run PROC
    PUSH AX
    PUSH BX
    PUSH CX

    MOV MNU_Selected, 0
    MOV MNU_AnimPhase, 0
    MOV MNU_AnimCnt, 0

    CALL MNU_DrawScreen
    CALL MNU_BootTune
    JMP MNU_StartLoop

MNU_RedrawAll:
    CALL MNU_DrawScreen

MNU_StartLoop:
    CALL ENG_FlushKeys

MNU_InputLoop:
    CALL ENG_GetKey             ; Non-blocking poll (AX=0 if no key)
    CMP AX, 0
    JNE MNU_HandleKey

    ; Attract-mode marquee light chase (~180ms per step)
    MOV AX, 45
    CALL ENG_Delay
    INC MNU_AnimCnt
    CMP MNU_AnimCnt, 4
    JB MNU_InputLoop
    MOV MNU_AnimCnt, 0
    INC MNU_AnimPhase
    CMP MNU_AnimPhase, 3
    JB MNU_DoLights
    MOV MNU_AnimPhase, 0
MNU_DoLights:
    CALL MNU_DrawLights
    JMP MNU_InputLoop

MNU_HandleKey:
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
    CALL SNK_Play
    MOV BL, 0
    CALL MNU_GameOver
    JMP MNU_RedrawAll

MNU_PlayBreak:
    CALL BRK_Play
    MOV BL, 1
    CALL MNU_GameOver
    JMP MNU_RedrawAll

MNU_PlayTetris:
    CALL TET_Play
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

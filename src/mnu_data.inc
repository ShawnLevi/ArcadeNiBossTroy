; ============================================================================
; src\mnu_data.inc - Stylized 8-Bit Arcade Menu & Game Over (Prefix: MNU_)
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
; Pixel Art Legend for MNU_DrawArt:
;   '#' = 0DBh (full block)    '^' = 0DFh (top half block)
;   '_' = 0DCh (bottom half)   '.' = 0B1h (shaded block)
; ============================================================================

; Menu state & attract-mode animation
MNU_Selected    DB 0            ; 0=Snake, 1=Breakout, 2=Tetris, 3=Exit
MNU_CurGame     DB 0            ; Active game index (0..2)
MNU_LastScore   DW 0            ; Final score returned in AX by last game
MNU_IsNewHigh   DB 0            ; 1 if last score beat the high score
MNU_AnimPhase   DB 0            ; 0..2 chasing marquee light color phase
MNU_AnimCnt     DB 0            ; Frame divider for marquee animation

; Session high scores: [0]=Snake, [2]=Breakout, [4]=Tetris
MNU_HighScores  DW 0, 0, 0

; 3-row 8-bit pixel-art logo: "BOSS TROY" (41 cols wide)
MNU_MarqTop     DB ' [ ARCADE NI ] ', 0
MNU_MarqBot     DB ' TEAM BOMBA * 8-BIT ', 0
MNU_Logo1       DB '###_ _##_ _### _###   #### ###_ _##_ #  #', 0
MNU_Logo2       DB '#_## #  # ^##_ ^##_    ##  ###^ #  # ^##^', 0
MNU_Logo3       DB '###^ ^##^ ###^ ###^    ##  # ^# ^##^  ## ', 0
MNU_BannerBlink DB '>>> INSERT COIN  *  PRESS ENTER TO PLAY <<<', 0

; Panel titles & menu options
MNU_MenuTitle   DB ' [ 1P GAME SELECT ] ', 0
MNU_PrevTitle   DB ' [ 8-BIT PREVIEW ] ', 0
MNU_MenuHint    DB 'UP/DN or W/S | 1-4 | ENTER', 0

MNU_Opt0        DB '1. SNAKE    - Grid Slither', 0
MNU_Opt1        DB '2. BREAKOUT - Brick Smash ', 0
MNU_Opt2        DB '3. TETRIS   - Block Stack ', 0
MNU_Opt3        DB '4. EXIT     - Quit to DOS ', 0

; 4-row 8-bit mini-art previews (20 cols wide each)
MNU_PrevSnk1    DB '  _#######_         ', 0
MNU_PrevSnk2    DB '  ##     ##         ', 0
MNU_PrevSnk3    DB '  ##  ####^         ', 0
MNU_PrevSnk4    DB '  ^###^    [SNAKE]  ', 0

MNU_PrevBrk1    DB ' ### ### ### ### ###', 0
MNU_PrevBrk2    DB ' ### ### ### ### ###', 0
MNU_PrevBrk3    DB '         *          ', 0
MNU_PrevBrk4    DB '      ^#####^       ', 0

MNU_PrevTet1    DB '   ##     ####      ', 0
MNU_PrevTet2    DB '   ##       ###     ', 0
MNU_PrevTet3    DB '  ####  ###  #      ', 0
MNU_PrevTet4    DB ' ###### ##### ##    ', 0

MNU_PrevExt1    DB '    _##########_    ', 0
MNU_PrevExt2    DB '    #   EXIT   #    ', 0
MNU_PrevExt3    DB '    #  TO DOS  #    ', 0
MNU_PrevExt4    DB '    ^##########^    ', 0

; High score panel labels
MNU_ScoreDiv    DB '--------------------------', 0
MNU_ScoreHdr    DB 'HIGH SCORES:', 0
MNU_BlinkTag    DB 'BLINK ON', 0
MNU_LblSnake    DB 'SNAKE    :', 0
MNU_LblBreak    DB 'BREAKOUT :', 0
MNU_LblTetris   DB 'TETRIS   :', 0

; Footer bar (split cleanly into two DB lines)
MNU_Footer      DB '1P: UP/DN or W/S | ENTER/SPACE: START | '
                DB '1-4: QUICK | ESC: QUIT', 0

; 3-row 8-bit pixel-art "GAME OVER" logo (41 cols wide)
MNU_GoArt1      DB '_### _##_ #__# ####   _##_ #  # #### ###_', 0
MNU_GoArt2      DB '# _# #### #### ###    #  # #__# ###  ###^', 0
MNU_GoArt3      DB '^##^ #  # #  # ####   ^##^ ^##^ #### # ^#', 0
MNU_GoGameLbl   DB 'GAME        : ', 0
MNU_GoScoreLbl  DB 'FINAL SCORE : ', 0
MNU_GoHighLbl   DB 'HIGH SCORE  : ', 0
MNU_GoNewHigh   DB '***  NEW HIGH SCORE!!  ***', 0
MNU_GoPrompt    DB 'PRESS ANY KEY TO CONTINUE...', 0

MNU_NameSnake   DB 'SNAKE', 0
MNU_NameBreak   DB 'BREAKOUT', 0
MNU_NameTetris  DB 'TETRIS', 0

; ============================================================================
; src\mnu_data.inc - Arcade Menu & Game Over Data (Prefix: MNU_)
; ============================================================================
; NOTE: No segment directives (.MODEL/.DATA/.CODE) allowed in .INC files!
; ============================================================================

; Menu state
MNU_Selected    DB 0            ; 0=Snake, 1=Breakout, 2=Tetris, 3=Exit
MNU_CurGame     DB 0            ; Active game index (0..2)
MNU_LastScore   DW 0            ; Final score returned in AX by last game
MNU_IsNewHigh   DB 0            ; 1 if last score beat the high score

; Session high scores: [0]=Snake, [2]=Breakout, [4]=Tetris
MNU_HighScores  DW 0, 0, 0

; Header banner strings
MNU_BannerTitle DB ENG_CH_BLOCK, ENG_CH_SQ, '  A R C A D E   N I   B O S S   T R O Y  ', ENG_CH_SQ, ENG_CH_BLOCK, 0
MNU_BannerSub   DB 'TEAM BOMBA  -  80x25 RETRO x86 TEXT-MODE ARCADE', 0
MNU_BannerBlink DB '>>> INSERT COIN  *  PRESS ENTER TO PLAY <<<', 0

; Panel titles & labels
MNU_MenuTitle   DB ' [ SELECT GAME ] ', 0
MNU_ScoreTitle  DB ' [ HIGH SCORES ] ', 0
MNU_MenuHint    DB 'Use UP/DOWN or 1-4, then ENTER', 0

; Selectable menu items
MNU_Opt0        DB '1. SNAKE      - Grid Slither ', 0
MNU_Opt1        DB '2. BREAKOUT   - Brick Smasher', 0
MNU_Opt2        DB '3. TETRIS     - Block Stacker', 0
MNU_Opt3        DB '4. EXIT       - Return to DOS', 0

; High score panel labels
MNU_LblSnake    DB 'SNAKE    :', 0
MNU_LblBreak    DB 'BREAKOUT :', 0
MNU_LblTetris   DB 'TETRIS   :', 0
MNU_ScoreDiv    DB '----------------------', 0
MNU_InfoMode    DB 'VIDEO  : 80x25 VGA', 0
MNU_InfoBlink1  DB 'BLINK  : ', 0
MNU_InfoBlink2  DB 'ACTIVE', 0
MNU_InfoTeam    DB 'TEAM   : BOMBA', 0

; Footer controls legend
MNU_Footer      DB 'UP/DOWN or W/S: Move | ENTER/SPACE: Play | 1-4: Quick | ESC: Quit', 0

; Game Over modal strings
MNU_GoTitle     DB '***   G A M E   O V E R   ***', 0
MNU_GoGameLbl   DB 'GAME        : ', 0
MNU_GoScoreLbl  DB 'FINAL SCORE : ', 0
MNU_GoHighLbl   DB 'HIGH SCORE  : ', 0
MNU_GoNewHigh   DB '***  NEW HIGH SCORE!!  ***', 0
MNU_GoPrompt    DB 'PRESS ANY KEY TO RETURN TO MENU', 0

MNU_NameSnake   DB 'SNAKE', 0
MNU_NameBreak   DB 'BREAKOUT', 0
MNU_NameTetris  DB 'TETRIS', 0

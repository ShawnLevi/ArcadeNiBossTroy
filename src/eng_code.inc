; ============================================================================
; src\eng_code.inc - Shared Engine Procedures (Prefix: ENG_)
; ============================================================================
; All procedures preserve modified registers (except return register AX)
; and use pure 8086 instructions compatible with both MASM and TASM.
; ============================================================================

; ----------------------------------------------------------------------------
; ENG_InitVideo
;   Sets 80x25 16-color text mode, enables hardware blinking (bit 7),
;   hides the text cursor, and seeds ENG_RandSeed from BIOS timer.
; ----------------------------------------------------------------------------
ENG_InitVideo PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX

    ; Set 80x25 color text mode
    MOV AX, 0003h
    INT 10h

    ; Enable blinking attribute bit (bit 7 = blink instead of bright bg)
    MOV AX, 1003h
    MOV BL, 01h
    MOV BH, 00h
    INT 10h

    ; Hide cursor (bit 5 of CH = 1)
    MOV AH, 01h
    MOV CX, 2607h
    INT 10h

    ; Set fastest BIOS typematic rate (250ms delay, 30/sec) for menu UI
    MOV AX, 0305h
    MOV BX, 0000h
    INT 16h

    ; Seed PRNG from BIOS system clock ticks (CX:DX)
    MOV AH, 00h
    INT 1Ah
    CMP DX, 0
    JNE ENG_IV_SeedOk
    MOV DX, 0ACE1h
ENG_IV_SeedOk:
    MOV ENG_RandSeed, DX

    POP DX
    POP CX
    POP BX
    POP AX
    RET
ENG_InitVideo ENDP

; ----------------------------------------------------------------------------
; ENG_KbdISR
;   Hardware INT 09h keyboard interrupt handler. Tracks live held-key state
;   (ENG_KeyDown) and single-shot rising-edge presses (ENG_KeyPress) directly
;   from port 60h with zero BIOS typematic repeat delay.
; ----------------------------------------------------------------------------
ENG_KbdISR PROC FAR
    PUSH AX
    PUSH BX
    PUSH DS

    MOV AX, @DATA
    MOV DS, AX

    IN AL, 60h                  ; Read raw scan code from keyboard controller

    CMP AL, 0E0h                ; Ignore extended-key prefix bytes
    JE ENG_KI_Eoi
    CMP AL, 0E1h
    JE ENG_KI_Eoi

    TEST AL, 80h                ; Bit 7 = 1 means key released (break)
    JNZ ENG_KI_Up

    ; Key pressed (make): AL = 0..7Fh
    XOR AH, AH
    MOV BX, AX
    CMP BYTE PTR ENG_KeyDown[BX], 0
    JNE ENG_KI_Eoi              ; Already held -> ignore hardware repeat
    MOV BYTE PTR ENG_KeyDown[BX], 1
    MOV BYTE PTR ENG_KeyPress[BX], 1
    JMP ENG_KI_Eoi

ENG_KI_Up:
    AND AL, 7Fh                 ; Clear break bit -> scan code 0..7Fh
    XOR AH, AH
    MOV BX, AX
    MOV BYTE PTR ENG_KeyDown[BX], 0

ENG_KI_Eoi:
    MOV AL, 20h                 ; Non-specific EOI to master 8259 PIC
    OUT 20h, AL

    POP DS
    POP BX
    POP AX
    IRET
ENG_KbdISR ENDP

; ----------------------------------------------------------------------------
; ENG_KbdInit
;   Installs ENG_KbdISR on INT 09h for real-time game input. Safe to call
;   repeatedly (no-op if already installed). Must pair with ENG_KbdDone.
; ----------------------------------------------------------------------------
ENG_KbdInit PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI
    PUSH ES

    CMP ENG_KbdActive, 1
    JE ENG_KBI_Done

    XOR SI, SI
    MOV CX, 128
ENG_KBI_Clr:
    MOV BYTE PTR ENG_KeyDown[SI], 0
    MOV BYTE PTR ENG_KeyPress[SI], 0
    INC SI
    LOOP ENG_KBI_Clr

    ; Save original INT 09h vector (ES:BX)
    MOV AX, 3509h
    INT 21h
    MOV ENG_OldInt9Off, BX
    MOV ENG_OldInt9Seg, ES

    ; Install ENG_KbdISR on INT 09h
    PUSH DS
    MOV AX, CS
    MOV DS, AX
    MOV DX, OFFSET ENG_KbdISR
    MOV AX, 2509h
    INT 21h
    POP DS

    MOV ENG_KbdActive, 1

ENG_KBI_Done:
    POP ES
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
ENG_KbdInit ENDP

; ----------------------------------------------------------------------------
; ENG_KbdDone
;   Restores the original BIOS INT 09h vector and drains the BIOS key buffer.
; ----------------------------------------------------------------------------
ENG_KbdDone PROC
    PUSH AX
    PUSH DX

    CMP ENG_KbdActive, 0
    JE ENG_KBD_Done

    PUSH DS
    MOV DX, ENG_OldInt9Off
    MOV AX, ENG_OldInt9Seg
    MOV DS, AX
    MOV AX, 2509h
    INT 21h
    POP DS

    MOV ENG_KbdActive, 0

ENG_KBD_Flush:
    MOV AH, 01h
    INT 16h
    JZ ENG_KBD_Done
    MOV AH, 00h
    INT 16h
    JMP ENG_KBD_Flush

ENG_KBD_Done:
    POP DX
    POP AX
    RET
ENG_KbdDone ENDP

; ----------------------------------------------------------------------------
; ENG_IsKeyDown
;   Checks whether a key is currently physically held down (INT 09h mode).
;   Input:  AL = hardware scan code (0..127, e.g. ENG_SC_LEFT)
;   Output: AL = 1 if held down, 0 otherwise (AH = 0)
; ----------------------------------------------------------------------------
ENG_IsKeyDown PROC
    PUSH BX
    AND AL, 7Fh
    XOR AH, AH
    MOV BX, AX
    MOV AL, BYTE PTR ENG_KeyDown[BX]
    POP BX
    RET
ENG_IsKeyDown ENDP

; ----------------------------------------------------------------------------
; ENG_ConsumeKey
;   Checks and atomically clears a rising-edge key press (INT 09h mode).
;   Input:  AL = hardware scan code (0..127, e.g. ENG_SC_SPACE)
;   Output: AL = 1 if newly pressed since last check, 0 otherwise (AH = 0)
; ----------------------------------------------------------------------------
ENG_ConsumeKey PROC
    PUSH BX
    AND AL, 7Fh
    XOR AH, AH
    MOV BX, AX
    CLI
    MOV AL, BYTE PTR ENG_KeyPress[BX]
    MOV BYTE PTR ENG_KeyPress[BX], 0
    STI
    POP BX
    RET
ENG_ConsumeKey ENDP

; ----------------------------------------------------------------------------
; ENG_RestoreVideo
;   Restores BIOS keyboard (if hooked), 80x25 text mode, and visible cursor.
; ----------------------------------------------------------------------------
ENG_RestoreVideo PROC
    PUSH AX
    PUSH CX

    CALL ENG_KbdDone

    MOV AX, 0003h
    INT 10h

    MOV AH, 01h
    MOV CX, 0607h
    INT 10h

    POP CX
    POP AX
    RET
ENG_RestoreVideo ENDP

; ----------------------------------------------------------------------------
; ENG_ClearScreen
;   Clears entire 80x25 screen via direct video memory (0B800h).
;   Input:  BH = color attribute byte (e.g. 07h)
; ----------------------------------------------------------------------------
ENG_ClearScreen PROC
    PUSH AX
    PUSH CX
    PUSH DI
    PUSH ES

    MOV AX, ENG_VRAM
    MOV ES, AX
    XOR DI, DI
    MOV AL, 20h                 ; Space character
    MOV AH, BH                  ; Color attribute
    MOV CX, 2000                ; 80 * 25 cells
    CLD
    REP STOSW

    POP ES
    POP DI
    POP CX
    POP AX
    RET
ENG_ClearScreen ENDP

; ----------------------------------------------------------------------------
; ENG_PutChar
;   Writes one character + attribute directly to 0B800h video RAM.
;   Input:  DL = column (0..79)
;           DH = row (0..24)
;           AL = ASCII / CP437 character
;           BL = color attribute
; ----------------------------------------------------------------------------
ENG_PutChar PROC
    PUSH AX
    PUSH BX
    PUSH DX
    PUSH DI
    PUSH ES

    CMP DL, ENG_COLS
    JAE ENG_PC_Done
    CMP DH, ENG_ROWS
    JAE ENG_PC_Done

    MOV BH, AL                  ; Save char in BH (attr stays in BL)

    ; DI = (DH * 80 + DL) * 2
    XOR AH, AH
    MOV AL, DH
    SHL AX, 1
    SHL AX, 1
    SHL AX, 1
    SHL AX, 1                   ; AX = row * 16
    MOV DI, AX
    SHL AX, 1
    SHL AX, 1                   ; AX = row * 64
    ADD DI, AX                  ; DI = row * 80
    XOR DH, DH
    ADD DI, DX                  ; DI = row * 80 + col
    SHL DI, 1                   ; DI = byte offset

    MOV AX, ENG_VRAM
    MOV ES, AX
    MOV AL, BH                  ; AL = character
    MOV AH, BL                  ; AH = attribute
    MOV ES:[DI], AX

ENG_PC_Done:
    POP ES
    POP DI
    POP DX
    POP BX
    POP AX
    RET
ENG_PutChar ENDP

; ----------------------------------------------------------------------------
; ENG_DrawText
;   Draws a null-terminated string starting at (DL, DH).
;   Input:  DL = start column (0..79)
;           DH = row (0..24)
;           BL = color attribute
;           SI = offset of null-terminated string in DS
; ----------------------------------------------------------------------------
ENG_DrawText PROC
    PUSH AX
    PUSH DX
    PUSH SI

ENG_DT_Loop:
    MOV AL, BYTE PTR [SI]
    CMP AL, 0
    JE ENG_DT_Done
    CALL ENG_PutChar
    INC SI
    INC DL
    CMP DL, ENG_COLS
    JB ENG_DT_Loop

ENG_DT_Done:
    POP SI
    POP DX
    POP AX
    RET
ENG_DrawText ENDP

; ----------------------------------------------------------------------------
; ENG_FillRect
;   Fills a rectangle with a character and color attribute.
;   Input:  DL = left col, DH = top row
;           CL = width, CH = height
;           AL = fill character, BL = color attribute
; ----------------------------------------------------------------------------
ENG_FillRect PROC
    PUSH CX
    PUSH DX

    CMP CL, 0
    JE ENG_FR_Done
    CMP CH, 0
    JE ENG_FR_Done

ENG_FR_RowLoop:
    PUSH CX
    PUSH DX
ENG_FR_ColLoop:
    CALL ENG_PutChar
    INC DL
    DEC CL
    JNZ ENG_FR_ColLoop
    POP DX
    POP CX
    INC DH
    DEC CH
    JNZ ENG_FR_RowLoop

ENG_FR_Done:
    POP DX
    POP CX
    RET
ENG_FillRect ENDP

; ----------------------------------------------------------------------------
; ENG_DrawBox
;   Draws a double-line CP437 box border (does not clear the interior).
;   Input:  DL = left col, DH = top row
;           CL = width (>= 2), CH = height (>= 2)
;           BL = border color attribute
; ----------------------------------------------------------------------------
ENG_DrawBox PROC
    PUSH AX
    PUSH CX
    PUSH DX

    CMP CL, 2
    JB ENG_DB_Skip
    CMP CH, 2
    JAE ENG_DB_Start
ENG_DB_Skip:
    JMP ENG_DB_Done

ENG_DB_Start:

    MOV ENG_BoxLeft, DL
    MOV ENG_BoxTop, DH

    MOV AL, DL
    ADD AL, CL
    DEC AL
    MOV ENG_BoxRight, AL

    MOV AL, DH
    ADD AL, CH
    DEC AL
    MOV ENG_BoxBot, AL

    ; Four corners
    MOV DL, ENG_BoxLeft
    MOV DH, ENG_BoxTop
    MOV AL, ENG_CH_TL
    CALL ENG_PutChar

    MOV DL, ENG_BoxRight
    MOV DH, ENG_BoxTop
    MOV AL, ENG_CH_TR
    CALL ENG_PutChar

    MOV DL, ENG_BoxLeft
    MOV DH, ENG_BoxBot
    MOV AL, ENG_CH_BL
    CALL ENG_PutChar

    MOV DL, ENG_BoxRight
    MOV DH, ENG_BoxBot
    MOV AL, ENG_CH_BR
    CALL ENG_PutChar

    ; Top and bottom horizontal edges
    MOV DL, ENG_BoxLeft
    INC DL
ENG_DB_HLoop:
    CMP DL, ENG_BoxRight
    JAE ENG_DB_VStart
    MOV AL, ENG_CH_H
    MOV DH, ENG_BoxTop
    CALL ENG_PutChar
    MOV DH, ENG_BoxBot
    CALL ENG_PutChar
    INC DL
    JMP ENG_DB_HLoop

    ; Left and right vertical edges
ENG_DB_VStart:
    MOV DH, ENG_BoxTop
    INC DH
ENG_DB_VLoop:
    CMP DH, ENG_BoxBot
    JAE ENG_DB_Done
    MOV AL, ENG_CH_V
    MOV DL, ENG_BoxLeft
    CALL ENG_PutChar
    MOV DL, ENG_BoxRight
    CALL ENG_PutChar
    INC DH
    JMP ENG_DB_VLoop

ENG_DB_Done:
    POP DX
    POP CX
    POP AX
    RET
ENG_DrawBox ENDP

; ----------------------------------------------------------------------------
; ENG_GetKey
;   Non-blocking keyboard check via BIOS INT 16h.
;   Output: AX = 0 if no key is available;
;           otherwise AH = scan code, AL = ASCII code.
; ----------------------------------------------------------------------------
ENG_GetKey PROC
    MOV AH, 01h
    INT 16h
    JZ ENG_GK_None
    MOV AH, 00h
    INT 16h
    RET
ENG_GK_None:
    XOR AX, AX
    RET
ENG_GetKey ENDP

; ----------------------------------------------------------------------------
; ENG_WaitKey
;   Blocking wait for a keystroke (works in both BIOS INT 16h & INT 09h modes).
;   Output: AH = scan code, AL = ASCII code (AL=0 in INT 09h mode).
; ----------------------------------------------------------------------------
ENG_WaitKey PROC
    CMP ENG_KbdActive, 1
    JE ENG_WK_Int9
    MOV AH, 00h
    INT 16h
    RET

ENG_WK_Int9:
    PUSH BX
ENG_WK_Loop:
    XOR BX, BX
ENG_WK_Scan:
    CMP BYTE PTR ENG_KeyPress[BX], 0
    JNE ENG_WK_Got
    INC BX
    CMP BX, 128
    JB ENG_WK_Scan
    HLT
    JMP ENG_WK_Loop

ENG_WK_Got:
    MOV BYTE PTR ENG_KeyPress[BX], 0
    MOV AH, BL
    XOR AL, AL
    POP BX
    RET
ENG_WaitKey ENDP

; ----------------------------------------------------------------------------
; ENG_FlushKeys
;   Clears all pending keystrokes (works in both BIOS INT 16h & INT 09h modes).
; ----------------------------------------------------------------------------
ENG_FlushKeys PROC
    PUSH AX
    CMP ENG_KbdActive, 1
    JE ENG_FK_Int9

ENG_FK_Loop:
    MOV AH, 01h
    INT 16h
    JZ ENG_FK_Done
    MOV AH, 00h
    INT 16h
    JMP ENG_FK_Loop

ENG_FK_Int9:
    PUSH CX
    PUSH SI
    XOR SI, SI
    MOV CX, 128
ENG_FK_ClrLoop:
    MOV BYTE PTR ENG_KeyPress[SI], 0
    INC SI
    LOOP ENG_FK_ClrLoop
    POP SI
    POP CX

ENG_FK_Done:
    POP AX
    RET
ENG_FlushKeys ENDP

; ----------------------------------------------------------------------------
; ENG_Delay
;   Consistent frame delay in DOSBox using INT 15h AH=86h (microseconds),
;   with an automatic BIOS timer-tick (INT 1Ah) fallback if unsupported.
;   Input:  AX = delay in milliseconds (e.g. 50 = ~20 FPS, 100 = ~10 FPS)
; ----------------------------------------------------------------------------
ENG_Delay PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX

    CMP AX, 0
    JE ENG_DL_Done

    MOV BX, AX                  ; Save ms for fallback
    MOV DX, 1000
    MUL DX                      ; DX:AX = ms * 1000 microseconds
    MOV CX, DX                  ; CX = high word
    MOV DX, AX                  ; DX = low word
    MOV AH, 86h
    INT 15h
    JNC ENG_DL_Done

    ; Fallback: BIOS timer tick (~55 ms per tick)
    MOV AX, BX
    XOR DX, DX
    MOV CX, 55
    DIV CX
    CMP AX, 0
    JNE ENG_DL_TickOk
    MOV AX, 1
ENG_DL_TickOk:
    MOV BX, AX
    MOV AH, 00h
    INT 1Ah
    MOV CX, DX                  ; Start tick (low word)
ENG_DL_WaitTick:
    MOV AH, 00h
    INT 1Ah
    SUB DX, CX
    CMP DX, BX
    JB ENG_DL_WaitTick

ENG_DL_Done:
    POP DX
    POP CX
    POP BX
    POP AX
    RET
ENG_Delay ENDP

; ----------------------------------------------------------------------------
; ENG_Random
;   16-bit Linear Congruential Generator (full period 65536).
;   Output: AX = pseudo-random unsigned 16-bit value
; ----------------------------------------------------------------------------
ENG_Random PROC
    PUSH DX
    MOV AX, ENG_RandSeed
    MOV DX, 25173
    MUL DX
    ADD AX, 13849
    MOV ENG_RandSeed, AX
    POP DX
    RET
ENG_Random ENDP

; ----------------------------------------------------------------------------
; ENG_RandRange
;   Returns a pseudo-random unsigned integer in [0, AX - 1].
;   Input:  AX = range N (returns 0 if N = 0)
;   Output: AX = random value in 0 .. N-1
; ----------------------------------------------------------------------------
ENG_RandRange PROC
    PUSH BX
    PUSH DX

    CMP AX, 0
    JE ENG_RR_Zero
    MOV BX, AX
    CALL ENG_Random
    XCHG AL, AH                 ; Promote higher-entropy upper bits
    XOR DX, DX
    DIV BX
    MOV AX, DX
    JMP ENG_RR_Done

ENG_RR_Zero:
    XOR AX, AX
ENG_RR_Done:
    POP DX
    POP BX
    RET
ENG_RandRange ENDP

; ----------------------------------------------------------------------------
; ENG_PrintNum
;   Prints an unsigned 16-bit integer in decimal at (DL, DH).
;   Input:  AX = unsigned 16-bit value (0..65535)
;           DL = start column (0..79)
;           DH = row (0..24)
;           BL = color attribute
; ----------------------------------------------------------------------------
ENG_PrintNum PROC
    PUSH AX
    PUSH CX
    PUSH DX
    PUSH SI
    PUSH DI

    MOV DI, DX                  ; Preserve starting (DL, DH)
    XOR CX, CX
    MOV SI, 10

    CMP AX, 0
    JNE ENG_PN_DivLoop
    MOV DX, DI
    MOV AL, '0'
    CALL ENG_PutChar
    JMP ENG_PN_Done

ENG_PN_DivLoop:
    XOR DX, DX
    DIV SI                      ; AX = quotient, DX = remainder
    ADD DL, '0'
    PUSH DX
    INC CX
    CMP AX, 0
    JNE ENG_PN_DivLoop

    MOV DX, DI                  ; Restore starting (DL, DH)
ENG_PN_PrintLoop:
    POP AX
    CALL ENG_PutChar
    INC DL
    LOOP ENG_PN_PrintLoop

ENG_PN_Done:
    POP DI
    POP SI
    POP DX
    POP CX
    POP AX
    RET
ENG_PrintNum ENDP

; ----------------------------------------------------------------------------
; ENG_Beep
;   Plays a short PC speaker tone (PIT channel 2).
;   Input:  AX = PIT divisor (freq = 1193180 / AX; e.g. 2280 ~ 523Hz C5)
;           CX = duration in milliseconds
; ----------------------------------------------------------------------------
ENG_Beep PROC
    PUSH AX
    PUSH BX
    PUSH CX

    CMP AX, 0
    JE ENG_BP_Done
    CMP CX, 0
    JE ENG_BP_Done

    MOV BX, AX
    MOV AL, 0B6h
    OUT 43h, AL
    MOV AX, BX
    OUT 42h, AL
    MOV AL, AH
    OUT 42h, AL

    IN AL, 61h
    OR AL, 03h
    OUT 61h, AL

    MOV AX, CX
    CALL ENG_Delay

    IN AL, 61h
    AND AL, 0FCh
    OUT 61h, AL

ENG_BP_Done:
    POP CX
    POP BX
    POP AX
    RET
ENG_Beep ENDP

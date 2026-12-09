; ======================================================================
; File   : src\brk_code.inc
; Owner  : Jhaztene Monte
; Branch : breakout
; Breakout: entry point is  breakout  (CALLed from the menu). Paddle, ball bounce, coloured bricks, lives, win/lose.
; ======================================================================


breakout:
    call cls
    TXT 2,0,0Dh,m_break
    TXT 15,0,07h,m_score
    TXT 28,0,07h,m_lives
    TXT 38,0,07h,m_hi
    NUM 41,0,0Fh,hi_b
    TXT 50,0,08h,m_help2
    mov bl,9
    mov bh,1
    mov cl,62
    mov ch,24
    mov dl,09h
    call box
    mov word ptr [bscore],0
    mov byte ptr [blives],3
    mov byte ptr [bdelay],2
    mov byte ptr [bpx],31
    mov byte ptr [blevel],1
    mov byte ptr [bbx],0
    mov byte ptr [bby],0
    call mkbricks
    call brhud
    call brreset
@@loop:
    call waitframe
@@keys:
    call getkey
    or al,al
    jz @@nokey
    call brkey
    jc @@quit
    jmp @@keys
@@nokey:
    cmp byte ptr [bserve],0
    je @@play
    call brserve
    jmp @@loop
@@play:
    inc byte ptr [bcnt]
    mov al,[bcnt]
    cmp al,[bdelay]
    jb @@loop
    mov byte ptr [bcnt],0
    call brmove
    or al,al
    jz @@chkclear
    call brlost
    or al,al
    jz @@loop
    mov ax,[bscore]
    mov si,offset hi_b
    call endgame
    ret
@@chkclear:
    cmp word ptr [bleft],0
    jne @@loop
    call brlevel
    jmp @@loop
@@quit:
    mov ax,[bscore]
    mov si,offset hi_b
    call uphi
    ret

; brkey : AL = key.  CF set on Esc.
brkey:
    cmp al,27
    je @@esc
    cmp al,'p'
    je @@pause
    cmp al,'a'
    je @@left
    cmp al,'d'
    je @@right
    cmp al,' '
    je @@go
    cmp al,'w'
    je @@go
    clc
    ret
@@left:
    mov al,[bpx]
    sub al,4
    cmp al,10
    jae @@sl
    mov al,10
@@sl:
    mov [bpx],al
    call drawpaddle
    clc
    ret
@@right:
    mov al,[bpx]
    add al,4
    cmp al,61
    jbe @@sr
    mov al,61
@@sr:
    mov [bpx],al
    call drawpaddle
    clc
    ret
@@go:
    cmp byte ptr [bserve],0
    je @@no
    mov byte ptr [bserve],0
    mov bl,2
    call ENG_RandRange
    shl al,1
    dec al                      ; -1 or +1
    mov [bdx],al
    mov byte ptr [bdy],0FFh         ; up
@@no:
    clc
    ret
@@pause:
    call dopause
    clc
    ret
@@esc:
    stc
    ret

; brmove : move the ball one step.  AL = 1 if the ball was lost.
brmove:
    mov bl,[bbx]
    mov bh,[bby]
    mov ax,0720h
    call putc                   ; erase old ball
    mov al,[bbx]
    add al,[bdx]
    mov [bnx],al
    mov al,[bby]
    add al,[bdy]
    mov [bny],al
    call brwalls
    call brbricks
    or al,al
    jnz @@stay
    call brpaddle
    or al,al
    jnz @@lost
    mov al,[bnx]
    mov [bbx],al
    mov al,[bny]
    mov [bby],al
@@stay:
    mov bl,[bbx]
    mov bh,[bby]
    mov ax,00F07h
    call putc
    xor al,al
    ret
@@lost:
    mov al,1
    ret

; brwalls : bounce the new position off the left / right / top walls
brwalls:
    mov al,[bnx]
    cmp al,10
    jae @@r
    mov ah,20
    sub ah,al
    mov [bnx],ah
    neg byte ptr [bdx]
    jmp @@t
@@r: cmp al,69
    jbe @@t
    mov ah,138
    sub ah,al
    mov [bnx],ah
    neg byte ptr [bdx]
@@t: cmp byte ptr [bny],2
    jae @@d
    mov byte ptr [bny],2
    mov byte ptr [bdy],1
@@d: ret

; brbricks : AL = 1 if the new position hit a brick (brick is removed)
brbricks:
    mov al,[bny]
    cmp al,3
    jb @@no
    cmp al,7
    ja @@no
    sub al,3
    mov ch,al                   ; row
    mov al,[bnx]
    sub al,10
    shr al,2
    mov cl,al                   ; column
    mov al,ch
    mov bl,15
    mul bl
    xor bh,bh
    mov bl,cl
    add ax,bx
    mov si,ax
    cmp byte ptr [bricks+si],0
    je @@no
    mov byte ptr [bricks+si],0
    dec word ptr [bleft]
    add word ptr [bscore],10
    mov bl,cl
    mov bh,ch
    xor cl,cl
    call drawbrick
    neg byte ptr [bdy]
    call brhud
    mov al,1
    ret
@@no:
    xor al,al
    ret

; brpaddle : handle the paddle row.  AL = 1 if the ball is lost.
brpaddle:
    mov al,[bny]
    cmp al,22
    jb @@ok
    jne @@lost
    cmp byte ptr [bdy],0
    jl @@ok
    mov al,[bnx]
    sub al,[bpx]
    inc al
    cmp al,10
    ja @@lost
    or al,al
    jnz @@c1
    mov al,1
@@c1:
    cmp al,10
    jne @@c2
    mov al,9
@@c2:
    dec al                      ; AL = hit offset 0..8
    xor ah,ah
    mov si,ax
    mov al,[bdxtab+si]
    or al,al
    jnz @@set
    mov al,1
    cmp byte ptr [bdx],0
    jge @@set
    mov al,0FFh
@@set:
    mov [bdx],al
    mov byte ptr [bdy],0FFh
    mov byte ptr [bny],21
@@ok:
    xor al,al
    ret
@@lost:
    mov al,1
    ret

; brlost : lose a life.  AL = 1 if the game is over.
brlost:
    dec byte ptr [blives]
    call brhud
    cmp byte ptr [blives],0
    je @@over
    call brreset
    xor al,al
    ret
@@over:
    mov al,1
    ret

; brlevel : all bricks gone -> new wall, bonus
brlevel:
    add word ptr [bscore],100
    inc byte ptr [blevel]
    cmp byte ptr [blevel],4
    jb @@k
    mov byte ptr [bdelay],1
@@k: call mkbricks
    call brhud
    call brreset
    ret

brreset:
    mov byte ptr [bserve],1
    mov byte ptr [bcnt],0
    call drawpaddle
    call brserve
    ret

; brserve : park the ball on top of the paddle
brserve:
    mov bl,[bbx]
    mov bh,[bby]
    mov ax,0720h
    call putc
    mov al,[bpx]
    add al,4
    mov [bbx],al
    mov byte ptr [bby],21
    mov bl,al
    mov bh,21
    mov ax,00F07h
    call putc
    ret

brhud:
    NUM 21,0,0Fh,bscore
    mov al,[blives]
    add al,'0'
    mov ah,0Eh
    mov bl,34
    mov bh,0
    call putc
    ret

drawpaddle:
    pusha
    mov bh,22
    mov bl,10
    mov ax,0720h
    mov cx,60
@@c: call putc
    inc bl
    loop @@c
    mov bl,[bpx]
    mov ax,00BDBh
    mov cx,9
@@p: call putc
    inc bl
    loop @@p
    popa
    ret

mkbricks:
    mov word ptr [bleft],75
    xor bh,bh
@@r: xor bl,bl
@@c: mov al,bh
    mov cl,15
    mul cl
    xor ch,ch
    mov cl,bl
    add ax,cx
    mov si,ax
    mov byte ptr [bricks+si],1
    mov cl,1
    call drawbrick
    inc bl
    cmp bl,15
    jb @@c
    inc bh
    cmp bh,5
    jb @@r
    ret

; drawbrick : BL=column 0..14, BH=row 0..4, CL=1 draw / 0 erase
drawbrick:
    pusha
    xor ax,ax
    mov al,bh
    mov si,ax
    mov ch,[battr+si]
    mov al,bl
    shl al,2
    add al,10
    mov dl,al
    mov al,bh
    add al,3
    mov dh,al
    mov bx,dx
    or cl,cl
    jz @@erase
    mov ah,ch
    mov al,0DEh
    call putc
    inc bl
    mov al,0DBh
    call putc
    inc bl
    call putc
    inc bl
    mov al,0DDh
    call putc
    jmp @@out
@@erase:
    mov ax,0720h
    call putc
    inc bl
    call putc
    inc bl
    call putc
    inc bl
    call putc
@@out:
    popa
    ret

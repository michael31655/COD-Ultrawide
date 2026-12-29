# Call of Duty 2, renderer: drawing a movie. Runs in place of the call at 0x1002F681 to the function at 0x1002F510,
# which copies the movie's picture into the rectangle x, y, w, h. Placed in the zero bytes after the DLL's code.
# Holds no fixed addresses, so the DLL's relocation table does not have to know about it.
#   python movie.py     prints the bytes for COD2-Ultrawide.cs
.intel_syntax noprefix
.set HERE,      0x1010B500        # file offset 0x10B500
.set DRAW,      0x1002F510        # eax = picture, ecx = rows; stack: x, y, w, h, columns
.set FLUSH,     0x1003AD10        # draws the pictures collected so far
.set WAITING,   0x1070BFD0        # their number of corners
.set WAITING2,  0x1070BFE0
.set DEVICE,    0x101D1BF8
.set SCREEN,    0x101D4824
.text
start:
    pushad                        # now x is at esp+36, y +40, w +44, h +48
    call 1f
1:  pop ebp
.set AT, HERE + (1b - start)
    # Pictures handed over earlier wait until the image changes. A movie is copied at once, so the black
    # the game fills wide screens with would land on top of it. Draw what waits first.
    mov eax, [ebp + WAITING - AT]
    or eax, [ebp + WAITING2 - AT]
    jz 2f
    lea eax, [ebp + FLUSH - AT]
    call eax
2:  mov eax, [esp + 48]           # a movie is a 4:3 picture
    lea eax, [eax * 4]
    cdq
    push 3
    pop ecx
    idiv ecx
    mov edi, eax                  # its width at 4:3
    mov esi, [esp + 44]
    sub esi, edi
    jle 3f                        # not wider: leave it
    shr esi, 1                    # black on each side
    mov eax, [esp + 36]
    mov edx, [esp + 40]
    mov ecx, [esp + 48]
    add ecx, edx
    mov ebx, [esp + 44]
    add ebx, eax
    push ecx                      # right side: from the picture to x + w
    push ebx
    push edx
    lea ebx, [eax + esi]
    add ebx, edi
    push ebx
    push ecx                      # left side: from x to the picture
    lea ebx, [eax + esi]
    push ebx
    push edx
    push eax
    mov ebx, esp
    call side
    add ebx, 16
    call side
    add esp, 32
    add [esp + 36], esi
    mov [esp + 44], edi
3:  popad
    jmp start + DRAW - HERE
side:                             # device->ColorFill(screen, rectangle, black)
    mov eax, [ebp + DEVICE - AT]
    push 0xFF000000
    push ebx
    push dword ptr [ebp + SCREEN - AT]
    push eax
    mov eax, [eax]
    call dword ptr [eax + 0x8C]
    ret

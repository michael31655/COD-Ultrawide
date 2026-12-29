.intel_syntax noprefix
.set HERE,      0x1010B500
.set DRAW,      0x1002F510
.set FLUSH,     0x1003AD10
.set WAITING,   0x1070BFD0
.set WAITING2,  0x1070BFE0
.set DEVICE,    0x101D1BF8
.set SCREEN,    0x101D4824
.text
start:
    pushad
    call 1f
1:  pop ebp
.set AT, HERE + (1b - start)
    mov eax, [ebp + WAITING - AT]
    or eax, [ebp + WAITING2 - AT]
    jz 2f
    lea eax, [ebp + FLUSH - AT]
    call eax
2:  mov eax, [esp + 48]
    lea eax, [eax * 4]
    cdq
    push 3
    pop ecx
    idiv ecx
    mov edi, eax
    mov esi, [esp + 44]
    sub esi, edi
    jle 3f
    shr esi, 1
    mov eax, [esp + 36]
    mov edx, [esp + 40]
    mov ecx, [esp + 48]
    add ecx, edx
    mov ebx, [esp + 44]
    add ebx, eax
    push ecx
    push ebx
    push edx
    lea ebx, [eax + esi]
    add ebx, edi
    push ebx
    push ecx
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
side:
    mov eax, [ebp + DEVICE - AT]
    push 0xFF000000
    push ebx
    push dword ptr [ebp + SCREEN - AT]
    push eax
    mov eax, [eax]
    call dword ptr [eax + 0x8C]
    ret

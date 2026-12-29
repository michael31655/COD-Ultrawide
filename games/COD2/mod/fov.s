.intel_syntax noprefix
.set HERE,    0x1010B600
.set RENDER,  0x10025BF0
.set FIND,    0x101D4A3C
.set STORE,   0x101D4A84
.set WORLD,   0x101D1B9C
.set REFUSED, 0x1074AFF0
.text
start:
    pushad
    call 1f
1:  pop ebp
.set AT, HERE + (1b - start)
    cmp dword ptr [ebp + REFUSED - AT], 0
    jne 9f
    cmp dword ptr [ebp + WORLD - AT], 0
    je 9f
    lea eax, [ebp + name - 1b]
    push eax
    call dword ptr [ebp + FIND - AT]
    pop ecx
    test eax, eax
    jz 9f
    mov esi, eax
    mov edi, [ebp + number - 1b]
    mov eax, [esi + 8]
    cmp eax, edi
    je 9f
    cmp eax, 0x42820000
    jb 9f
    cmp eax, 0x42D20000
    ja 9f
    push edi
    push esi
    call dword ptr [ebp + STORE - AT]
    add esp, 8
    cmp [esi + 8], edi
    je 9f
    inc dword ptr [ebp + REFUSED - AT]
9:  popad
    jmp start + RENDER - HERE
name:
    .asciz "cg_fov"
number:
    .long 0

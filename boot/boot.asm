[BITS 16]
[ORG 0x7C00]

start:
    cli
    cld
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    mov [boot_drive], dl

    in al, 0x92
    or al, 2
    out 0x92, al

    xor ax, ax
    mov es, ax
    mov bx, 0x7E00
    mov ah, 0x02
    mov al, 3
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    mov ax, 0x1000
    mov es, ax
    xor bx, bx
    mov ah, 0x02
    mov al, 14
    mov ch, 0
    mov cl, 5
    mov dh, 0
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    mov ax, 0x11C0
    mov es, ax
    xor bx, bx
    mov ah, 0x02
    mov al, 10
    mov ch, 0
    mov cl, 1
    mov dh, 1
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    xor ax, ax
    mov es, ax
    jmp 0x0000:stage2

disk_error:
    mov ax, 0xB800
    mov gs, ax
    mov word [gs:160], 0x0C45
    cli
    hlt
    jmp disk_error

boot_drive db 0

times 510 - ($ - $$) db 0
dw 0xAA55

stage2:
    cli
    cld
    lgdt [gdt32_desc]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:pm32_entry

align 8
gdt32_start:
    dq 0x0000000000000000
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt32_end:

gdt32_desc:
    dw gdt32_end - gdt32_start - 1
    dd gdt32_start

[BITS 32]
pm32_entry:
    cld
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    mov edi, 0x1000
    mov cr3, edi
    xor eax, eax
    mov ecx, 6144
    rep stosd

    mov dword [0x1000], 0x2003

    mov dword [0x2000], 0x3003
    mov dword [0x2008], 0x4003
    mov dword [0x2010], 0x5003
    mov dword [0x2018], 0x6003

    mov edi, 0x3000
    mov eax, 0x00000083
    mov ecx, 2048
.map_4g:
    mov dword [edi], eax
    mov dword [edi + 4], 0
    add eax, 0x00200000
    add edi, 8
    loop .map_4g

    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax

    lgdt [gdt64_desc]
    jmp 0x08:lm64_entry

align 8
gdt64_start:
    dq 0x0000000000000000
    dq 0x00AF9A000000FFFF
    dq 0x00AF92000000FFFF
gdt64_end:

gdt64_desc:
    dw gdt64_end - gdt64_start - 1
    dd gdt64_start

[BITS 64]
lm64_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov rsp, 0x90000

    mov rax, 0x10000
    jmp rax

times 2048 - ($ - $$) db 0

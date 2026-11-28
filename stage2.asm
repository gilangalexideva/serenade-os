[org 0x8000]
[bits 16]
stage2:
    mov [drive], dl
    mov si, msg
.p: lodsb
    test al, al
    jz .done
    mov ah, 0x0e
    int 0x10
    jmp .p
.done:
    in al, 0x92
    or al, 2
    out 0x92, al
    mov ah, 0x42
    mov dl, [drive]
    mov si, dap
    int 0x13
    jc disk_fail
    call get_memmap
    cli
    lgdt [gdt_desc]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:pm32
get_memmap:
    xor ebx, ebx
    xor bp, bp
    mov di, 0x5010
.next:
    mov eax, 0xE820
    mov edx, 0x534D4150
    mov ecx, 24
    mov dword [di+20], 1
    int 0x15
    jc .done
    cmp eax, 0x534D4150
    jne .done
    jcxz .skip
    inc bp
    add di, 24
    cmp bp, 100
    jae .done
.skip:
    test ebx, ebx
    jnz .next
.done:
    movzx eax, bp
    mov [0x5000], eax
    ret

[bits 32]
pm32:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7000

    mov edi, 0x1000
    xor eax, eax
    mov ecx, 0xC00
    rep stosd

    mov dword [0x1000], 0x2003
    mov dword [0x2000], 0x3003
    mov edi, 0x3000
    mov eax, 0x83
    mov ecx, 512
.pd:
    mov [edi], eax
    add eax, 0x200000
    add edi, 8
    loop .pd

    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax
    mov eax, 0x1000
    mov cr3, eax
    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax
    jmp 0x18:lm64

[bits 64]
default abs
lm64:
    mov rsp, 0x90000
    mov rax, 0x10000
    jmp rax
msg: db "stage 2 ok", 13, 10, 0
disk_fail:
    hlt
    jmp disk_fail
drive: db 0
align 4
dap:
    db 0x10, 0
    dw 32
    dw 0x0000
    dw 0x1000
    dq 9
align 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
    dq 0x00AF9A000000FFFF
gdt_desc:
    dw gdt_desc - gdt - 1
    dw gdt

times 4096-($-$$) db 0

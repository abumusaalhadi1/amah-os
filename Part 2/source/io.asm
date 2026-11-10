BITS 32

global outb
global inb

; void outb(unsigned short port, unsigned char data)
outb:
    mov dx, [esp + 4]
    mov al, [esp + 8]
    out dx, al
    ret

; unsigned char inb(unsigned short port)
inb:
    mov dx, [esp + 4]
    in al, dx
    movzx eax, al
    ret

section .note.GNU-stack noalloc noexec nowrite progbits

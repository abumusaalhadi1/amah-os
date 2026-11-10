BITS 32

global outb

; outb(unsigned short port, unsigned char data)
; C calling convention (cdecl):
; [esp + 4] = port
; [esp + 8] = data

outb:
    mov dx, [esp + 4]
    mov al, [esp + 8]
    out dx, al
    ret

section .note.GNU-stack noalloc noexec nowrite progbits

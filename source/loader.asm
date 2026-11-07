BITS 32

global loader

; Multiboot v1 header
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -(MAGIC_NUMBER + FLAGS)

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    ; Store a recognisable value in EAX
    mov eax, 0xCAFEBABE

.halt:
    jmp .halt
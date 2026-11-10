BITS 32

global loader
extern kmain

; Multiboot v1 header
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -(MAGIC_NUMBER + FLAGS)

; Reserve 4 KB for the kernel stack
KERNEL_STACK_SIZE equ 4096

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    ; Initialise the stack for C
    mov esp, kernel_stack + KERNEL_STACK_SIZE

    ; Keep the Task 1 verification value
    mov eax, 0xCAFEBABE

    ; Transfer control to the C kernel
    call kmain

.halt:
    jmp .halt

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE

section .note.GNU-stack noalloc noexec nowrite progbits
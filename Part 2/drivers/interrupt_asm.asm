BITS 32

global interrupt_handler_33
global interrupt_handler_32
extern interrupt_handler

interrupt_handler_33:
    ; IRQ1 does not automatically push an error code.
    push dword 0
    push dword 33

    pusha
    cld

    ; Pass the interrupt number to the C handler.
    push dword [esp + 32]
    call interrupt_handler
    add esp, 4

    popa

    ; Remove interrupt number and dummy error code.
    add esp, 8
    iretd

interrupt_handler_32:
    push dword 0
    push dword 32

    pusha
    cld

    push dword [esp + 32]
    call interrupt_handler
    add esp, 4

    popa
    add esp, 8
    iretd

section .note.GNU-stack noalloc noexec nowrite progbits

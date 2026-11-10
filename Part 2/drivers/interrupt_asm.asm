BITS 32

global interrupt_handler_33
extern interrupt_handler

interrupt_handler_33:
    ; IRQ1 does not automatically push an error code.
    push dword 0
    push dword 33

    pusha

    ; Pass the interrupt number to the C handler.
    push dword [esp + 32]
    call interrupt_handler
    add esp, 4

    popa

    ; Remove interrupt number and dummy error code.
    add esp, 8
    iretd

section .note.GNU-stack noalloc noexec nowrite progbits

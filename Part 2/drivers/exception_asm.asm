BITS 32

extern kernel_panic
global exception_stubs

section .text

%macro EXCEPTION 1
exception_%1:
    ; These exceptions already push a CPU error code.
    %if %1 != 8 && %1 != 10 && %1 != 11 && %1 != 12 && %1 != 13 && %1 != 14 && %1 != 17 && %1 != 21 && %1 != 29 && %1 != 30
        push dword 0
    %endif

    push dword %1
    jmp exception_common
%endmacro

%assign i 0
%rep 32
    EXCEPTION i
    %assign i i+1
%endrep

exception_common:
    cli
    pusha
    cld

    mov eax, [esp + 32]    ; exception vector
    mov edx, [esp + 36]    ; error code
    mov ecx, [esp + 40]    ; saved EIP

    push ecx
    push edx
    push eax
    call kernel_panic

.halt:
    hlt
    jmp .halt

section .rodata
align 4

exception_stubs:
%macro EXCEPTION_ADDRESS 1
    dd exception_%1
%endmacro

%assign i 0
%rep 32
    EXCEPTION_ADDRESS i
    %assign i i+1
%endrep

section .note.GNU-stack noalloc noexec nowrite progbits

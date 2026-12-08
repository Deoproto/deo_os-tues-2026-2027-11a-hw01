default rel

section .data
    number db "0099", 0
    buffer times 20 db 0

section .text
    global _start

parse:
    xor rbx, rbx

.loop:
    movzx rax, byte [rsi]
    test rax, rax
    jz .done

    sub rax, '0'
    imul rbx, rbx, 10
    add rbx, rax

    inc rsi
    jmp .loop

.done:
    ret

print:
    mov rax, rbx
    lea rdi, [buffer + 19]
    mov rcx, 10

.convert_loop:
    xor rdx, rdx
    div rcx
    add dl, '0'
    mov [rdi], dl
    dec rdi
    test rax, rax
    jnz .convert_loop

    inc rdi
    lea rdx, [buffer + 20]
    sub rdx, rdi

    mov rsi, rdi
    mov rax, 1
    mov rdi, 1
    syscall
    ret

_start:
    mov rsi, number
    call parse

    inc rbx

    call print

    mov rax, 60
    mov rdi, 0
    syscall
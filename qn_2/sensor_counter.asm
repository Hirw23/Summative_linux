; ================================================================
;  Question 2 – Sensor Log Line Counter (Ubuntu/WSL Friendly)
; ================================================================

global _start

SECTION .data
filename:       db "sensor_log.txt", 0
msg_prefix:     db "Total sensor readings: ", 0
newline:        db 10
buffer_size:    equ 4096

SECTION .bss
buffer:         resb buffer_size
num_str:        resb 20

SECTION .text

_start:

; ---------- open file ----------
        mov     rax, 2                ; sys_open
        mov     rdi, filename
        mov     rsi, 0                ; O_RDONLY
        mov     rdx, 0
        syscall
        mov     r12, rax              ; save file descriptor

; ---------- read file ----------
        mov     rax, 0                ; sys_read
        mov     rdi, r12
        mov     rsi, buffer
        mov     rdx, buffer_size
        syscall
        mov     r13, rax              ; bytes actually read

; ---------- count lines ----------
        xor     rcx, rcx              ; line counter = 0
        xor     rbx, rbx              ; index = 0

        cmp     r13, 0
        je      convert_and_print     ; empty file → 0 lines

        inc     rcx                   ; at least 1 line exists

count_loop:
        cmp     rbx, r13
        jge     convert_and_print
        mov     al, [buffer + rbx]
        cmp     al, 10                ; newline?
        jne     skip
        inc     rcx
skip:
        inc     rbx
        jmp count_loop

; ---------- convert integer to ASCII ----------
convert_and_print:
        mov     rax, rcx              ; number to convert
        mov     rdi, num_str + 19
        mov     byte [rdi], 0         ; null-terminate

int_to_ascii:
        dec     rdi
        xor     rdx, rdx
        mov     rbx, 10
        div     rbx
        add     dl, '0'
        mov     [rdi], dl
        test    rax, rax
        jnz int_to_ascii

; ---------- print prefix ----------
        mov     rax, 1
        mov     rdi, 1
        mov     rsi, msg_prefix
        mov     rdx, 23               ; length of prefix
        syscall

; ---------- print number (WSL-friendly) ----------
        mov     rsi, rdi              ; REMOVE this line
        mov     rsi, num_str          ; start of number string

        ; compute length
        xor     rdx, rdx
find_len:
        cmp     byte [rsi + rdx], 0
        je print_number
        inc     rdx
        jmp find_len

print_number:
        mov     rax, 1
        mov     rdi, 1
        mov     rsi, num_str
        syscall

; ---------- print newline ----------
        mov     rax, 1
        mov     rdi, 1
        mov     rsi, newline
        mov     rdx, 1
        syscall

; ---------- exit ----------
        mov     rax, 60
        xor     rdi, rdi
        syscall


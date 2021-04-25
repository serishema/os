EXTERN kernel_main:PROC
.code 

PUBLIC kernel_start

;; kernel start routine
;; this is called with a pointer to a kernel parameter block as 
;; the first (and only) parameter. We need to pluck this off the
;; stack and pass it to the actual kernel entry point
;; after switching stacks to be in the higher half.
kernel_start:
	mov rsp,0FFFF800024000000h ; top of stack.
	mov rbp,rsp 
	; note to self: Integer arguments are passed in registers RCX, RDX, R8, and R9
	call kernel_main
l1: hlt  ; kernel should never return
    jmp l1
END
.data

gdt_start:
	; NULL descriptor
	dw 0 ; segment limit
	dw 0 ; segment base 
	db 0 ; base 16:23
	db 0 ; type and attrs
	db 0 ; limit 16:19 + flags 
	db 0 ; base 24:31 

	; RING 0 Code
	dw 0FFFFh ; limit
	dw 0     ; base 0:15
	db 0     ; base 16:23 
	db 9Ah   ; present, ring 0, read/execute
	db 0AFh  ; Long mode (x64) high limit 0xF 
	db 0 ; high base address

	; RING 0 Data 
	dw 0FFFFh ; limit
	dw 0 ; base 0:15
	db 0 ; base 16:23
	db 92h ; Present, Ring 0, data read/write 
	db 0CFh ; 32 bit, page granularity. 
	db 0 ; base 24:31 

	; RING 3 Code
	dw 0FFFFh ; limit
	dw 0     ; base 0:15
	db 0     ; base 16:23 
	db 0FAh   ; present, ring 0, read/execute
	db 0AFh  ; Long mode (x64) high limit 0xF 
	db 0 ; high base address

	; RING 3 Data 
	dw 0FFFFh ; limit
	dw 0 ; base 0:15
	db 0 ; base 16:23
	db 0F2h ; Present, Ring 0, data read/write 
	db 0CFh ; 32 bit, page granularity. 
	db 0 ; base 24:31 

	;; I will eventually need a TSS, but 
	;; I'll get to that when it's time.

gdtr_value:
	dw 65535 ; limit 
	dq gdt_start ; table ptr

.code 
PUBLIC load_gdt

load_gdt:
	cli
	lgdt FWORD PTR [gdtr_value]
	push rdx
	mov rax, 08h
	push rax ; retfq pops 64 bits and discards the high 48 bits for selector
	mov rax,clear_pipe
	push rax
	retfq
	clear_pipe:
	mov dx,03F8h ;; write to serial port so we know it worked
	mov al,'P'
	out dx,al
	nop
	mov ax,10h
	mov ds,ax
	mov es,ax
	mov fs,ax
	mov gs,ax
	mov ss,ax
	mov al,'M'
	out dx,al
	
	pop rdx
	ret
	
	
END
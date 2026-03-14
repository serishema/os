;; int_lowlevel.asm - Interrupt Handlers that forward to a C impliementation 
;;                    (if appropriate).
.code

PUBLIC KeEnableInterrupts
KeEnableInterrupts:
    sti
    ret 

PUBLIC Int0DivErrorLl
PUBLIC Int1DebugExceptionLl
PUBLIC Int2NmiLl
PUBLIC Int3BreakpointExceptionLl
PUBLIC Int4OverflowExceptionLl
PUBLIC Int5BoundRangeExceededLl
PUBLIC Int6InvalidOpcodeExceptionLl
PUBLIC Int7DevNotAvailableExceptionLl
PUBLIC Int8DoubleFaultLl
PUBLIC Int9CoProcSegOverrunLl
PUBLIC Int10InvalidTssLl
PUBLIC Int11SegmentNotPresentLl
PUBLIC Int12StackFaultLl
PUBLIC Int13GeneralProtectionLl
PUBLIC Int14PageFaultLl
PUBLIC Int16x87FPUELl
PUBLIC Int17AlignmentCheckLl
PUBLIC Int18MachineCheckLl
PUBLIC Int19SIMDFloatingPointExceptionLl
PUBLIC Int20VirtualizationExceptionLl
PUBLIC Int21ControlProtectionLl

;; CPU Exceptions - just placeholder for now 

Int0DivErrorLl:
    iretq

Int1DebugExceptionLl:
    iretq

Int2NmiLl:
    iretq

Int3BreakpointExceptionLl:
    iretq

Int4OverflowExceptionLl:
    iretq

Int5BoundRangeExceededLl:
    iretq

Int6InvalidOpcodeExceptionLl:
    iretq

Int7DevNotAvailableExceptionLl:
    iretq

Int8DoubleFaultLl:
    mov dx,03f8h
    mov al,'D'
    out dx,al
    mov al,'F'
    out dx,al
    cli 
    hlt
    iretq  ;; this doesn't make sense - instead write something to the serial port and halt

Int9CoProcSegOverrunLl:
    iretq

Int10InvalidTssLl:
    iretq

Int11SegmentNotPresentLl:
    iretq

Int12StackFaultLl:
    iretq

Int13GeneralProtectionLl:
    mov dx,03f8h
    mov al,'G'
    out dx,al
    mov al,'P'
    out dx,al
    cli 
    hlt
    
    iretq

Int14PageFaultLl:
    ;push rax
    ;push rdx
    mov dx,03f8h
    mov al,'P'
    out dx,al
    mov al,'F'
    out dx,al
    cli 
    hlt
    iretq

Int16x87FPUELl:
    iretq

Int17AlignmentCheckLl:
    iretq

Int18MachineCheckLl:
    iretq

Int19SIMDFloatingPointExceptionLl:
    iretq

Int20VirtualizationExceptionLl:
    iretq

Int21ControlProtectionLl:
    iretq

;; ISRs for IRQs 

PUBLIC IRQ0Ll
PUBLIC IRQ1Ll
PUBLIC IRQ3Ll
PUBLIC IRQ4Ll
PUBLIC IRQ5Ll
PUBLIC IRQ6Ll
PUBLIC IRQ7Ll
PUBLIC IRQ8Ll
PUBLIC IRQ9Ll
PUBLIC IRQ10Ll
PUBLIC IRQ11Ll
PUBLIC IRQ12Ll
PUBLIC IRQ13Ll
PUBLIC IRQ14Ll
PUBLIC IRQ15Ll

IRQ0Ll:
    push rax
    push rdx
    mov dx,03f8h
    mov al,"T"
    out dx,al
    mov dx,020h
    mov al,020h
    out dx,al
    pop rdx
    pop rax
    
    iretq

IRQ1Ll:
    iretq

IRQ3Ll:
    iretq

IRQ4Ll:
    iretq

IRQ5Ll:
    iretq

IRQ6Ll:
    iretq

IRQ7Ll:
    iretq

IRQ8Ll:
    iretq

IRQ9Ll:
    iretq

IRQ10Ll:
    iretq

IRQ11Ll:
    iretq

IRQ12Ll:
    iretq

IRQ13Ll:
    iretq

IRQ14Ll:
    iretq

IRQ15Ll:
    iretq

END
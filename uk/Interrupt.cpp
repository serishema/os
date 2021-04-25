#include <stdint.h>
#include <intrin.h>
#include "physmem.h"

#pragma pack(push,1)
typedef struct {
	uint16_t limit;
	uint64_t offset;
} IDTR;

typedef struct {
	uint16_t offset_low;
	uint16_t selector;
	uint8_t ist : 3;
	uint8_t must_be_zero1 : 5;
	uint8_t type : 4;
	uint8_t must_be_zero2 : 1;
	uint8_t dpl : 2;
	uint8_t present : 1;
	uint16_t offset_mid;
	uint32_t offset_high;
	uint32_t must_be_zero3;
} IDT_Entry; // this is only valid for x64 

#pragma pack(pop)

/* Exception Handler prototypes. 
   implementation is in int_lowlevel.asm 
*/

extern "C" void Int0DivErrorLl();
extern "C" void Int1DebugExceptionLl();
extern "C" void Int2NmiLl();
extern "C" void Int3BreakpointExceptionLl();
extern "C" void Int4OverflowExceptionLl();
extern "C" void Int5BoundRangeExceededLl();
extern "C" void Int6InvalidOpcodeExceptionLl();
extern "C" void Int7DevNotAvailableExceptionLl();
extern "C" void Int8DoubleFaultLl();
extern "C" void Int9CoProcSegOverrunLl(); // Intel Docs say this one is obsolete
extern "C" void Int10InvalidTssLl();
extern "C" void Int11SegmentNotPresentLl();
extern "C" void Int12StackFaultLl();
extern "C" void Int13GeneralProtectionLl();
extern "C" void Int14PageFaultLl(); 
// there is no Int15 apparently. I will treat it as reserved.
extern "C" void Int16x87FPUELl(); // this shouldn't occur on an X64 system
extern "C" void Int17AlignmentCheckLl();
extern "C" void Int18MachineCheckLl();
extern "C" void Int19SIMDFloatingPointExceptionLl(); 
extern "C" void Int20VirtualizationExceptionLl(); // some method of reflecting this to user mode will be nessecary
extern "C" void Int21ControlProtectionLl(); // we don't support this.

// end of assembly exception handler prototypes

#define PIC1 0x20
#define PIC2 0xA0
#define PIC1_COMMAND PIC1
#define PIC1_DATA (PIC1+1)
#define PIC2_COMMAND PIC2
#define PIC2_DATA (PIC2+1)
#define PIC_EOI 0x20

// the following "magic" numbers were copied and pasted
// from the OSDev wiki without verification. 
// -=ToDo=-: Find official reference material.

#define ICW1_ICW4	0x01		/* ICW4 (not) needed */
#define ICW1_SINGLE	0x02		/* Single (cascade) mode */
#define ICW1_INTERVAL4	0x04		/* Call address interval 4 (8) */
#define ICW1_LEVEL	0x08		/* Level triggered (edge) mode */
#define ICW1_INIT	0x10		/* Initialization - required! */

#define ICW4_8086	0x01		/* 8086/88 (MCS-80/85) mode */
#define ICW4_AUTO	0x02		/* Auto (normal) EOI */
#define ICW4_BUF_SLAVE	0x08		/* Buffered mode/slave */
#define ICW4_BUF_MASTER	0x0C		/* Buffered mode/master */
#define ICW4_SFNM	0x10		/* Special fully nested (not) */

static inline void IoWait() {
	__outbyte(0x80, 0); // send a byte to an unused port to wait one i/o cycle.
}

static inline void IoSendEoi(uint8_t irq) {
	if (irq > 8) {
		__outbyte(PIC2_COMMAND, PIC_EOI);
	}

	__outbyte(PIC1_COMMAND, PIC_EOI);
}

/* Remap the PIC interrupts so they start from
   vector 32 and don't conflict with CPU exceptions.
   This code will have to be ripped out and replaced 
   when I do Multi-Core.
*/
static void IoRemapPIC() {
	uint8_t offset1, offset2;
	uint8_t a1, a2;
	a1 = __inbyte(PIC1_DATA);
	a2 = __inbyte(PIC2_DATA);

	offset1 = 32;
	offset2 = offset1 + 8;

	__outbyte(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
	IoWait();
	__outbyte(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
	IoWait();
	__outbyte(PIC1_DATA, offset1);
	IoWait();
	__outbyte(PIC2_DATA, offset2);
	IoWait();
	__outbyte(PIC1_DATA, 4);
	IoWait();
	__outbyte(PIC2_DATA, 2);
	IoWait();

	__outbyte(PIC1_DATA, ICW4_8086);
	IoWait();
	__outbyte(PIC2_DATA, ICW4_8086);
	IoWait();

	__outbyte(PIC1_DATA, a1);
	IoWait();
	__outbyte(PIC2_DATA, a2);

}

/*************************************
 * IRQ Handler Prototypes            *
 *************************************
 Implimentation in int_lowlevel.asm 
 */

extern "C" void IRQ0Ll();
extern "C" void IRQ1Ll();
//extern "C" void IRQ2Ll(); there is no IRQ2
extern "C" void IRQ3Ll();
extern "C" void IRQ4Ll();
extern "C" void IRQ5Ll();
extern "C" void IRQ6Ll();
extern "C" void IRQ7Ll(); // Spurious interrupt (?) may require special handling
extern "C" void IRQ8Ll();
extern "C" void IRQ9Ll(); 
extern "C" void IRQ10Ll();
extern "C" void IRQ11Ll();
extern "C" void IRQ12Ll();
extern "C" void IRQ13Ll();
extern "C" void IRQ14Ll();
extern "C" void IRQ15Ll();

/* IDT */
IDT_Entry gIDT[255];
IDTR gIdtr;

inline uint16_t address_low(void* a) {
	return (uint16_t) ((uint64_t)a & 0xFFFF);
}

inline uint16_t address_mid(void* a) {
	return (uint16_t)(((uint64_t)a & 0xFFFF0000) >> 16);
}

inline uint32_t address_high(void* a) {
	return (uint32_t)(((uint64_t)a & 0xFFFFFFFF00000000) >> 32);
}

inline void populate_interrupt_gate(IDT_Entry* idt, uint16_t intno, void* ISRAddress) {
	idt[intno].offset_low = address_low(ISRAddress);
	idt[intno].offset_mid = address_mid(ISRAddress);
	idt[intno].offset_high = address_high(ISRAddress);
	idt[intno].ist = 0;
	idt[intno].type = 0b01110; // interrupt gate.
	idt[intno].dpl = 0; // syscall / sysret is used for system calls.
	idt[intno].present = 1;
	idt[intno].selector = 0x08; // ring 0, 64-bit code.

}

extern "C" void KeEnableInterrupts();
/* Call this after load_gdt in early startup.
*/
extern "C" void KeInitalizeInterrupts() {
	// clear the entire IDT to zero before we
	// begin so the present bits are clear
	// on unused entires.
	uint8_t* p = (uint8_t*) &gIDT;

	for (int i = 0; i < 255 * sizeof(IDT_Entry); i++) {
		p[i] = 0;
	}

	// exceptions.

	populate_interrupt_gate((IDT_Entry*)&gIDT, 0, &Int0DivErrorLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 1, &Int1DebugExceptionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 2, &Int2NmiLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 3, &Int3BreakpointExceptionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 4, &Int4OverflowExceptionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 5, &Int5BoundRangeExceededLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 6, &Int6InvalidOpcodeExceptionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 7, &Int7DevNotAvailableExceptionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 8, &Int8DoubleFaultLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 9, &Int9CoProcSegOverrunLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 10, &Int10InvalidTssLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 11, &Int11SegmentNotPresentLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 12, &Int12StackFaultLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 13, &Int13GeneralProtectionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 14, &Int14PageFaultLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 16, &Int16x87FPUELl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 17, &Int17AlignmentCheckLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 18, &Int18MachineCheckLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 19, &Int19SIMDFloatingPointExceptionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 20, &Int20VirtualizationExceptionLl);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 21, &Int21ControlProtectionLl);

	// IRQs 
	// these start from 32

	populate_interrupt_gate((IDT_Entry*)&gIDT, 32, &IRQ0Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 33, &IRQ1Ll);
	// populate_interrupt_gate((IDT_Entry*)&gIDT, 34, &IRQ2Ll); IRQ2 is not used
	populate_interrupt_gate((IDT_Entry*)&gIDT, 35, &IRQ3Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 36, &IRQ4Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 37, &IRQ5Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 38, &IRQ6Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 39, &IRQ7Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 40, &IRQ8Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 41, &IRQ9Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 42, &IRQ10Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 43, &IRQ11Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 44, &IRQ12Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 45, &IRQ13Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 36, &IRQ14Ll);
	populate_interrupt_gate((IDT_Entry*)&gIDT, 37, &IRQ15Ll);

	gIdtr.limit = 255 * sizeof(IDT_Entry);
	gIdtr.offset = (uint64_t) &gIDT;
	
	// Remap the PIC
	IoRemapPIC();

	// load the new IDT and enable interrupts 
	__lidt(&gIdtr); 
	
	KeEnableInterrupts(); // _enable is a library function masqurading as a compiler intrinstic
	                      // so we have to enable interrupts from assembly.

}
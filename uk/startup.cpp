
#include "../gnu-efi/boot/bootparams.h"
#include "console.h"
#include "physmem.h"
#include "paging.h"
#include <intrin.h>

void PrintSerial(const char* str);

void PrintSerial(const char* str) {
	int i = 0;
	while (str[i] != 0) {
		__outbyte(0x3F8, str[i]);
        i++;
	}
}

void PrintSerialUIntHex(uint64_t value) {
	char hexTo_StringOutput[128];
	uint64_t* valPtr = &value;
	uint8_t* ptr;
	uint8_t tmp;
	uint8_t size = 8 * 2 - 1;
	for (uint8_t i = 0; i < size; i++) {
		ptr = ((uint8_t*)valPtr + i);
		tmp = ((*ptr & 0xF0) >> 4);
		hexTo_StringOutput[size - (i * 2 + 1)] = tmp + (tmp > 9 ? 55 : '0');
		tmp = ((*ptr & 0x0F));
		hexTo_StringOutput[size - (i * 2)] = tmp + (tmp > 9 ? 55 : '0');
	}
	hexTo_StringOutput[size + 1] = 0;
	PrintSerial(hexTo_StringOutput);
}


extern "C" void load_gdt(void);
extern void KeInitalizeInterrupts();

extern "C" {

	int kernel_main(KERNEL_PARAMETER_BLOCK* kParams) {
		Framebuffer* fb = &kParams->fb;
		load_gdt(); // note: interrupts are disabled after return from load_gdt
		KeInitalizeInterrupts();
        InitConsole(fb, kParams->console_font);
		//ClearConsole(0x0);
		InitMmFromEfi((EFI_MEMORY_DESCRIPTOR*)kParams->mMap, kParams->mMapSize, kParams->mMapDescSize);
		
		MmInitalizeIdentityPaging((EFI_MEMORY_DESCRIPTOR*)kParams->mMap, kParams->mMapSize, kParams->mMapDescSize);
		PrintSerial("Successfully Initalized Paging\n");
		while (1);
        


		return 123;
	}

};
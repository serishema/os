
#include "../edk2/ukboot/bootparams.h"
#include "console.h"
#include "physmem.h"
#include "paging.h"
#include "heap.h"
#include "per_cpu.h"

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


void InitKernelVmSpace(KERNEL_PARAMETER_BLOCK *kParams) {
	/* Virtual Space taken by kernel. */
	uint64_t KernelBase = 0xFFFF800000000000;
	uint64_t HeapStart = (uint64_t) kParams->StartOfKernelHeap;
	uint64_t KernelImageSize = (HeapStart - KernelBase) / 0x1000;
	VmSpaceAllocRange((void*)KernelBase, KernelImageSize);

	PrintSerial("Kernel Virtual Space\r\n");
	/* Virtual Space taken by kernel heap. */

	uint64_t HeapSizeInPages = kParams->InitalHeapSize / 0x1000;
	VmSpaceAllocRange((void*)HeapStart, HeapSizeInPages);
	PrintSerial("Heap Virtual Space\r\n");
	/* Virtual Space Taken by mapped physical memory.*/
	uint64_t MappedPhysMemBaseAddress = 0xFFFF800024000000;
	uint64_t mMapEntryCount = kParams->mMapSize / kParams->mMapDescSize;
	for (int i = 0; i < mMapEntryCount; i++) {
		EFI_MEMORY_DESCRIPTOR* desc = (EFI_MEMORY_DESCRIPTOR*)((uint64_t)kParams->mMap + (i * kParams->mMapDescSize));
		void* a = (void*) ((uint64_t)desc->physAddr + MappedPhysMemBaseAddress);
			VmSpaceAllocRange(a,desc->numPages);
	}

	PrintSerial("Mapped Physical Memory\r\n");

}

extern "C" void load_gdt(void);
extern "C" void KeInitalizeInterrupts();

extern "C" {

	int kernel_main(KERNEL_PARAMETER_BLOCK* kParams) {
		Framebuffer* fb = &kParams->fb;
		load_gdt(); // note: interrupts are disabled after return from load_gdt
		KeInitalizeInterrupts();
		MmInitalizeHeap(kParams->StartOfKernelHeap, kParams->InitalHeapSize);
		KePerCpuData = (PER_CPU_DATA*) MmHeapAlloc(sizeof(PER_CPU_DATA));
		KePerCpuData->currentVmSpace = NULL;
		InitKernelVmSpace(kParams);
		PrintSerial("Kernel Started\r\n");

		/* Deliberately cause a page fault

		   It turns out that address 0 is mapped because UEFI uses it for something.
		   Page fault handler works.
		   -=Todo=-: Write a nice register dump routine in assembly that shows CR2 
		             and all the CPU registers on the serial console.
		*/
		int* p = (int*) 0xFFFFFFFFFFFFFFFF;
		*p = 0x1234abcd;
		PrintSerial("returned from page fault handler\r\n"); // this should not happen.

		InitMmFromEfi((EFI_MEMORY_DESCRIPTOR*)kParams->mMap, kParams->mMapSize, kParams->mMapDescSize);
		
		/* Note to self: The framebuffer now needs to be mapped into virtual address space 
		                 by the kernel before use.
		*/
		while (1);
        //InitConsole(fb, kParams->console_font);
		//ClearConsole(0x0);
		
		
        


		return 123;
	}

};
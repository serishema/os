#include <stdint.h>
#include <intrin.h>
#include "efiMemory.h"
#include "physmem.h"

#pragma pack(push,1)
typedef struct {
	uint64_t present : 1; // 1
	uint64_t rw : 1;    // 2
	uint64_t user : 1; // 3
	uint64_t pwt : 1;  // 4
	uint64_t pcd : 1;  // 5
	uint64_t accessed : 1; // 6
	uint64_t ignored0 : 1;  // 7
	uint64_t reserved0 : 1; // 8
	uint64_t ignored1 : 4; // 12 
	uint64_t pdpt_addr : 36; // 48
	uint64_t reserved1 : 4; // 52
	uint64_t ignored : 11; // 63
	uint64_t execute_disable : 1; // 64
} PML4_ENTRY; // 64 bits -- verified with SDM

typedef struct {
	uint64_t present : 1; // 1
	uint64_t rw : 1;  // 2
	uint64_t user : 1; // 3
	uint64_t pwt : 1; // 4
	uint64_t pcd : 1; // 5
	uint64_t accessed : 1; // 6  
	uint64_t ignored0 : 1; // 7
	uint64_t page_size : 1; // 8 
	uint64_t ignored1 : 4; // 12 
	uint64_t pd_addr : 36; // 48
	uint64_t reserved0 : 4; // 52
	uint64_t ignored2 : 11; // 63
	uint64_t execute_disable : 1; // 64 
} PDPTE_ENTRY; // 64 bits -- checked against SDM

typedef struct {
	uint64_t present : 1; // 1
	uint64_t rw : 1; // 2
	uint64_t user : 1;  // 3
	uint64_t pwt : 1; // 4
	uint64_t pcd : 1; // 5
	uint64_t accessed : 1; // 6
	uint64_t ignored0 : 1; // 7
	uint64_t page_size : 1; // 8 
	uint64_t ignored1 : 4; // 12
	uint64_t pt_addr : 36; // 48
	uint64_t reserved0 : 4; // 52
	uint64_t ignoreed1 : 11; // 63
	uint64_t execute_disabled : 1; // 64
} PDIR_ENTRY; // 64 bits.

typedef struct {
	uint64_t present : 1;  // 1
	uint64_t rw : 1; // 2
	uint64_t user : 1;  // 3
	uint64_t pwt : 1;  // 4
	uint64_t pcd : 1;  // 5 
	uint64_t accessed : 1; // 6
	uint64_t dirty : 1; // 7
	uint64_t pat : 1;  // 8 
	uint64_t global : 1; // 9
	uint64_t ignored0 : 3; // 12 
	uint64_t page_addr : 36; // 48 
	uint64_t reserved0 : 4; // 52 
	uint64_t ignored1 : 7;  // 59 
	uint64_t prot_key : 4;  // 63 
	uint64_t execute_disable : 1; // 64
} PT_ENTRY; // 64 bits 

#pragma pack(pop)

PML4_ENTRY* KernelPML4; /* This will have to go into a per-cpu, per-thread data structure. */
extern void PrintSerial(const char* str);
extern void PrintSerialUIntHex(uint64_t value);
void MmMapPage(uint64_t phys, void* virt);

static void ZeroPage(void* vaddr) {
	uint8_t *p = (uint8_t*)vaddr;
	for (int i = 0; i < 4096; i++) {
		p[i] = 0;
	}
}

/* -=Todo=-: Find the page tables set up by 
             the bootloader and adjust our
			 pointers to them so that MmMapPage
			 will work.

			 MmMapPage will need to be changed
			 to take into account the higher
			 half virtual mapping of physical 
			 memory when setting and getting 
			 CR3.
*/


/* Identity Map all of ram from EFI memory map.
   once tested this will be moved to the boot
   loader to load kernel in the higher half. 

   MmInitalizeFromEfi must have been called
   before this is called.

   if EFI has set IA32_EFER.LA57 = 1 this will
   fail. -=Todo=-: is there a spec anywhere 
   that says what state the CPU is in on x64
   after ExitBootServices() has been called?
*/
void MmInitalizeIdentityPaging(EFI_MEMORY_DESCRIPTOR *MemMap,uint64_t mMapSize,uint64_t mMapDescrSize) {
	KernelPML4 = (PML4_ENTRY*) MmAllocPhysicalPage();
	ZeroPage(KernelPML4);
	PrintSerial("PML4 table zeroed.\r\n");
	uint64_t mMapEntryCount = mMapSize / mMapDescrSize;
	
	for (int i = 0; i < mMapEntryCount; i++) {
		EFI_MEMORY_DESCRIPTOR* desc = (EFI_MEMORY_DESCRIPTOR*)((uint64_t)MemMap + (i * mMapDescrSize));
		for (uint64_t j = 0; j < desc->numPages; j++) {
			uint64_t a = ((uint64_t)desc->physAddr) + ( j * 4096);
			MmMapPage(a, (void*)a);
		}
	}

	
	
	uint64_t NewCR3 = ((uint64_t)KernelPML4 & 0xFFFFFF000);
	PrintSerial("New CR3 is ");
	PrintSerialUIntHex(NewCR3);
	PrintSerial("\r\n");

	__writecr3(NewCR3); 

	PrintSerial("CR3 updated\r\n");
}

void MmMapPage(uint64_t phys, void* virt) {
	// walk the page table, allocating new pages 
	// for not present entries as nessecary.
	// Note: this only works with 4kb pages.

	
	uint64_t va = (uint64_t)virt;
	uint64_t PML4Index = (va >> 39) & 0x1ff;
	uint64_t PDPTRIndex = (va >> 30) & 0x1ff;
	uint64_t PDIRIndex = (va >> 21) & 0x1ff;
	uint64_t PTIndex = (va >> 12) & 0x1ff;

	PDPTE_ENTRY* PDPTR = NULL;

	if ((phys & 0xFFF) != 0) {
		PrintSerial("MmMapPage: Phsyical address not page aligned. Halting\r\n");
		while (1);
	}
	if ( ((uint64_t)virt & 0xFFF ) != 0) {
		PrintSerial("MmMapPage: Virtual address not page algined. Halting\r\n");
		while (1);
	}

	PrintSerial("Mapping ");
	PrintSerialUIntHex(va);
	PrintSerial(" to ");
	PrintSerialUIntHex(phys);
	PrintSerial("\r\n");

	PrintSerial("PML4Index = ");
	PrintSerialUIntHex(PML4Index);
	PrintSerial("\r\n");
	PrintSerial("PDPTRIndex = ");
	PrintSerialUIntHex(PDPTRIndex);
	PrintSerial("\r\n");
	PrintSerial("PDIRIndex = ");
	PrintSerialUIntHex(PDIRIndex);
	PrintSerial("\r\n");
	PrintSerial("PTIndex = ");
	PrintSerialUIntHex(PTIndex);
	PrintSerial("\r\n");
	// PML4
	if (KernelPML4[PML4Index].present == 0) {
		PDPTR = (PDPTE_ENTRY*) MmAllocPhysicalPage();
		ZeroPage(PDPTR);
		PrintSerial("New PDPT at ");
		PrintSerialUIntHex((uint64_t)PDPTR);
		PrintSerial("\r\n");
		KernelPML4[PML4Index].pdpt_addr = ((uint64_t)PDPTR) >> 12;
		KernelPML4[PML4Index].present = 1;
		KernelPML4[PML4Index].rw = 1;
	}
	else {
		PDPTR = (PDPTE_ENTRY*)(KernelPML4[PML4Index].pdpt_addr << 12);
	}
	PDIR_ENTRY* PDIR = NULL;
	// Page Directory Pointer Table 
	if (PDPTR[PDPTRIndex].present == 0) {
		PDIR = (PDIR_ENTRY*) MmAllocPhysicalPage();
		ZeroPage(PDIR);
		PrintSerial("New PDIR at ");
		PrintSerialUIntHex((uint64_t)PDIR);
		PrintSerial("\r\n");
		PDPTR[PDPTRIndex].pd_addr = ((uint64_t)PDIR) >> 12;
		PDPTR[PDPTRIndex].present = 1;
		PDPTR[PDPTRIndex].rw = 1;
	}
	else {
		PDIR = (PDIR_ENTRY*)(PDPTR[PDPTRIndex].pd_addr << 12);
	}
	PT_ENTRY* PTABLE = NULL;
	// Page Directory
	if (PDIR[PDIRIndex].present == 0) {
		PTABLE = (PT_ENTRY*)MmAllocPhysicalPage();
		ZeroPage(PTABLE);
		PrintSerial("New Page Table at ");
		PrintSerialUIntHex((uint64_t)PTABLE);
		PrintSerial("\r\n");
		PDIR[PDIRIndex].pt_addr = ((uint64_t)PTABLE) >> 12;
		PDIR[PDIRIndex].present = 1;
		PDIR[PDIRIndex].rw = 1;
	}
	else {
		PTABLE = (PT_ENTRY*) (PDIR[PDIRIndex].pt_addr << 12);
	}
	
	// now the actual page table manipulation

	PTABLE[PTIndex].page_addr = (phys & 0xFFFFFF000) >> 12;
	PTABLE[PTIndex].present = 1;
	

	// -=Todo=-: Add flags for read/write and stuff. In the future
	//           we will need to be able to set cache disable for
	//           the frame buffer, etc .

	PTABLE[PTIndex].rw = 1;

	PrintSerial("Page table page_addr = ");
	PrintSerialUIntHex(PTABLE[PTIndex].page_addr);
	PrintSerial("\r\n");
}


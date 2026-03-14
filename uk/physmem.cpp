#include <stdint.h>
#include "efiMemory.h"
#include "console.h"

uint8_t* freePageBitmap;
uint64_t freePageBitmapSize; // in bytes 

uint64_t freeMemory; // in Pages.
uint64_t segBase; 

#define PAGE_SIZE 4096

static bool FreePageBitmapGet(uint64_t index) {
	if (index > freePageBitmapSize * 8) {
		return false;
	}
	uint64_t byteIndex = index / 8;
	uint8_t bitIndex = index % 8;
	uint8_t bitIndexer = 0b10000000 >> bitIndex;

	return ((freePageBitmap[byteIndex] & bitIndexer) > 0);
}

static void FreePageBitmapSet(uint64_t index, bool value) {
	uint64_t byteIndex = index / 8;
	uint8_t bitIndex = index % 8;
	uint8_t bitIndexer = 0b10000000 >> bitIndex;

	freePageBitmap[byteIndex] &= ~bitIndexer;
	if (value) {
		freePageBitmap[byteIndex] |= bitIndexer;
	}
}

/* Note: the bootloader has already initalized the bitmap.
   we just need to find it and continue.
*/
void InitMmFromEfi(EFI_MEMORY_DESCRIPTOR* mMap, uint64_t mMapSize, uint64_t mMapDescrSize) {
	uint64_t mMapEntryCount = mMapSize / mMapDescrSize;

	void* largestFreeSegment = NULL;
	uint64_t largestFreeSegSize = 0; // In PAGES, Not bytes.

	for (int i = 0; i < mMapEntryCount; i++) {
		EFI_MEMORY_DESCRIPTOR *desc = (EFI_MEMORY_DESCRIPTOR*)((uint64_t)mMap + (i * mMapDescrSize));
		if (desc->type == 7) { // EfiConventionalMemory
			if (desc->numPages > largestFreeSegSize) {
				largestFreeSegment = desc->physAddr;
				largestFreeSegSize = desc->numPages;
			}
		}
	}

	freePageBitmap = (uint8_t*) (uint64_t) (largestFreeSegment) + 0xFFFF800024000000; // physical memory is mapped starting here.
	freePageBitmapSize = largestFreeSegSize / 8 ; // each bit is a page 

	segBase = (uint64_t) freePageBitmap;
}

void MmFreePhysicalPage(void* pbase) {
	uint64_t index = (uint64_t) ((uint64_t)(pbase)-segBase) / PAGE_SIZE;
	if (FreePageBitmapGet(index)) {
		FreePageBitmapSet(index, false);
		freeMemory++;
	}
	else {
		return;
	}
}

void* MmAllocPhysicalPage() {
	uint64_t index = 0;
	uint64_t address = 0;
	for (;index < freePageBitmapSize * 8;index++) {
		if (FreePageBitmapGet(index)) {
			continue;
		} else {
			address = (index * PAGE_SIZE) + segBase;
			FreePageBitmapSet(index,true);
			freeMemory--;
			return (void*)address;
			break;
		}
	}
	return (void*)address;
}

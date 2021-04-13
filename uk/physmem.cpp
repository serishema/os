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

	kprint("MM: Largest free segment is ");
	kprint_hexstring(largestFreeSegSize);
	kprint(" pages.\n");

	// initalize the bitmap at the base of the largest free memory
	// segment and set all pages in use.
	// if we had assert.h we'd assert not NULL and size > 0 here.
	freePageBitmap = (uint8_t*) largestFreeSegment;
	freePageBitmapSize = largestFreeSegSize / 8 ; // each bit is a page 

	for (int i = 0; i < freePageBitmapSize; i++) {
		freePageBitmap[i] = 0xff; // set all bits
	}

	
	/* We need to take into account the memory that the Used Pages bitmap
	   takes up. The example that I copied this design from doesn't 
	   seem to do so. I am going to have to work this out on a peice of paper
	   so I will end here for today.
	*/
	segBase = (uint64_t) freePageBitmap;
	uint64_t freePageBitmapSizeInPages = (freePageBitmapSize / PAGE_SIZE) + PAGE_SIZE;


	for (int i = freePageBitmapSizeInPages; i < largestFreeSegSize; i++) {
		FreePageBitmapSet(i, false);  // mark the rest of the segment available.
	}

	freeMemory = largestFreeSegSize - freePageBitmapSizeInPages;
	kprint("MM: Free memory is ");
	kprint_hexstring(freeMemory);
	kprint("pages\n");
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

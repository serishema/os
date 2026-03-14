/* heap.cpp - a simple kernel heap. Shamlessly copied from 
              ponchoOS code as writing a heap is not very 
			  interesting.

			  Modified to use a staticly allocated region
			  in virtual address space instead of allocating
			  and mapping a new page whenever there is not
			  enough space. The idea is that this will
			  behave something like the non-paged pool
			  in windows.

			  2/05/2021: Copying this code turned out to be more trouble than
			  it's worth. 
			  -=ToDo=-: Grab some graph paper and sketch out a better design.
*/
#include "heap.h"

void* heap_start;
void* heap_end;

HEAP_HEADER* lastSeg; // this is some type of performance optimization

void MmInitalizeHeap(void* heapStart, uint64_t heapsize)
{
	heap_start = heapStart;
	heap_end = (void*)((uint64_t)heapStart + heapsize);
	HEAP_HEADER* startSeg = (HEAP_HEADER*)heap_start;
	startSeg->next = NULL;
	startSeg->prev = NULL;
	startSeg->free = 1;
	startSeg->length = heapsize - sizeof(HEAP_HEADER);
	lastSeg = startSeg;
}

/* modified to be written in C style as I don't want to deal
   with the intracasies of writing C++ in kernel mode that can
   lead to problems.
*/
static void HeapCombineForward(HEAP_HEADER* node) {
	if (node->next == NULL) { return; }
	if (node->next->free == 0) { return; }
	if (node->next == lastSeg) { lastSeg = node; }

	if (node->next != NULL) {
		node->next->next->prev = node; // check this on a peice of paper 
	}

	node->next = node->next->next;

	node->length = node->length + node->next->length + sizeof(HEAP_HEADER);
}

static void HeapCombineBackward(HEAP_HEADER* node) {
	if (node->prev != NULL && node->prev->free) { 
		HeapCombineForward(node->prev); 
	}
}

void MmHeapFree(void* address) {
	HEAP_HEADER* segment = (HEAP_HEADER*)address - 1;
	segment->free = 1;
	HeapCombineForward(segment);
	HeapCombineBackward(segment);
}


/* Note: I am not 100% certian this is correct. */
static HEAP_HEADER* HeapSplitNode(HEAP_HEADER* node, uint64_t size) {
	if (size < 0x10) return NULL; // this appears to be to keep allocations 
								  // aligned on a 16 byte boundary.
	int64_t splitSegLength = node->length - size - sizeof(HEAP_HEADER);
	if (splitSegLength < 0x10) return NULL;

	HEAP_HEADER* newSplitHdr = (HEAP_HEADER*)((uint64_t)node + size + sizeof(HEAP_HEADER));
	// insert the new segment into the linked list
	
	
	if (node->next != NULL) {
		node->next->prev = newSplitHdr;
	}
	newSplitHdr->next = node->next;
	node->next = newSplitHdr;
	newSplitHdr->prev = node;
	newSplitHdr->length = splitSegLength;
	newSplitHdr->free = node->free;
	node->length = size;

	if (lastSeg == node) { lastSeg = newSplitHdr; }
	return newSplitHdr;
}

/* -=Todo=-: Test the heap with a usermode test harness running under
             windows as I suspect there is a bug lurking in here.
			 
*/
void* MmHeapAlloc(uint64_t size) {
	// make allocation 16 byte aligned
	if (size % 0x10 > 0) {
		size -= (size % 0x10);
		size += 0x10;
	}
	if (size == 0) { return NULL; } // can't allocate zero bytes.

	HEAP_HEADER* currentSeg = (HEAP_HEADER*)heap_start;
	while (true) {
		if (currentSeg->free) {
			if (currentSeg->length > size) {
				HeapSplitNode(currentSeg, size);
				currentSeg->free = 0;
				return (void*)((uint64_t)currentSeg + sizeof(HEAP_HEADER));
			}
			if (currentSeg->length == size) {
				currentSeg->free = 0;
				return (void*)((uint64_t)currentSeg + sizeof(HEAP_HEADER));
			}
		}
		if (currentSeg->next == NULL) { break; }
		currentSeg = currentSeg->next;
	}
	/* If we get here the non-paged pool is out of memory */
	return NULL; // fixme: do a panic screen (but video is not initalized yet.)
}
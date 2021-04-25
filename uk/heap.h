/* heap.h - kernel heap. */
#pragma once
#include <stdint.h>
#include <stddef.h>

typedef struct _HEAP_HEADER {
	uint64_t length;
	_HEAP_HEADER* next;
	_HEAP_HEADER* prev;
	uint8_t free;
} HEAP_HEADER;

/* We may need to call these from assembly language so make them
extern C.*/

extern "C" void MmInitalizeHeap(void* heapStart, uint64_t heapsize);
extern "C" void MmHeapFree(void* address);
extern "C" void* MmHeapAlloc(uint64_t size);
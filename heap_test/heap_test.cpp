/* heap_test.cpp - a simple test harness for the kernel mode heap.
                   this will hopefully reveal where the bug that 
				   halts after two memory allocations is.
*/
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <windows.h> // we need VirtualAlloc
#include "../uk/heap.h"
#include "../uk/vmspace.h"

int main(int argc, char** argv) {
	
	void* HeapStart = VirtualAlloc(NULL, 16384 * 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	assert(HeapStart != NULL);
	MmInitalizeHeap(HeapStart, 16384 * 4096);
	void* p1 = MmHeapAlloc(sizeof(uint64_t));
	void* p2 = MmHeapAlloc(sizeof(VM_SPACE_NODE));
	assert(p1 != p2);

	MmHeapFree(p1); 

	return 0;
}
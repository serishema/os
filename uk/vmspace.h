/* vmspace.h - a range tree for storing the current address space 
          layout and finding free addresses to map physical memory
          and I/O into.
*/
#pragma once
#include <stdint.h>

typedef struct _VM_SPACE_NODE {
    void* base; // must be page aligned
    uint64_t length; // in pages
    uint8_t user;
    uint8_t rw;
    uint8_t xd; 
    _VM_SPACE_NODE* left;
    _VM_SPACE_NODE* right;
    int height;
} VM_SPACE_NODE;

extern "C" void VmSpaceAllocRange(void* base, uint64_t numberOfPages);
extern "C" void* VmSpaceAlloc(uint64_t numberOfPages, uint8_t user);
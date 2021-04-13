#pragma once
#include <stdint.h>
#include "efiMemory.h" 

extern void MmInitalizeIdentityPaging(EFI_MEMORY_DESCRIPTOR* MemMap, uint64_t mMapSize, uint64_t mMapDescrSize);
extern void MmMapPage(uint64_t phys, void* virt);

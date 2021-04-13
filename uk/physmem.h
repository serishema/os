#pragma once
#include "efiMemory.h"

extern void InitMmFromEfi(EFI_MEMORY_DESCRIPTOR* mMap, uint64_t mMapSize, uint64_t mMapDescrSize);
extern void MmFreePhysicalPage(void* pbase);
extern void* MmAllocPhysicalPage();
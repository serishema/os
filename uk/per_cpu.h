#pragma once
#include <stdint.h>
#include "vmspace.h"

typedef struct _PER_CPU_DATA {
	VM_SPACE_NODE* currentVmSpace;
	// fixme: current thread, current kernel/user stacks, 
	// syscall save registers and goodness knows what else?
} PER_CPU_DATA;

extern PER_CPU_DATA* KePerCpuData; // what does NT call this?

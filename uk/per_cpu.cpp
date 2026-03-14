#include <stdint.h>
#include "per_cpu.h"

PER_CPU_DATA* KePerCpuData;

// -=Todo=-: write functions that handle the GSBase / KernelGSBase 
//           MSR stuff for swapgs. Probably in assembly, ugh.

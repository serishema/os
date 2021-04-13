/* mm_test.cpp - user mode test harness for physical memory manager
                 to facilitate testing under Windows with the VS 
                 debugging tools.
*/

#include <stdio.h>
#include <windows.h>
#include "../gnu-efi/boot/bootparams.h"
#include "../uk/physmem.h"

void kprint(const char* string) {
    printf("%s", string);
}

void kprint_hexstring(uint64_t value) {
    printf("%llx", value);
}

int main(int argc, char** argv) {
    EFI_MEMORY_DESCRIPTOR test_descriptor = {};

    test_descriptor.type = 7;
    
    test_descriptor.physAddr = VirtualAlloc(NULL, 512 * 1024 * 1024, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    test_descriptor.virtAddr = test_descriptor.physAddr;
    test_descriptor.numPages = (512 * 1024 * 1024) / 4096;

    InitMmFromEfi(&test_descriptor, sizeof(EFI_MEMORY_DESCRIPTOR), sizeof(EFI_MEMORY_DESCRIPTOR));
    void* test_ptr = MmAllocPhysicalPage();
    printf("test ptr = %llx", (uint64_t) test_ptr);
    MmFreePhysicalPage(test_ptr);


}
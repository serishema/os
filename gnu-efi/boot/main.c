#include <efi.h>
#include <efilib.h>

#include <stdint.h>
#include "ntimage.h"

#include "bootparams.h"


#define PSF1_MAGIC0 0x36
#define PSF1_MAGIC1 0x04

Framebuffer framebuffer;
Framebuffer InitializeGOP(){
	EFI_GUID gopGuid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
	EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;
	EFI_STATUS status;

	status = uefi_call_wrapper(BS->LocateProtocol, 3, &gopGuid, NULL, (void**)&gop);
	if(EFI_ERROR(status)){
		Print(L"Unable to locate GOP\n\r");
        while(1);
	}
	else
	{
		Print(L"GOP located\n\r");
	}

	framebuffer.BaseAddress = (void*)gop->Mode->FrameBufferBase;
	framebuffer.BufferSize = gop->Mode->FrameBufferSize;
	framebuffer.Width = gop->Mode->Info->HorizontalResolution;
	framebuffer.Height = gop->Mode->Info->VerticalResolution;
	framebuffer.PixelsPerScanLine = gop->Mode->Info->PixelsPerScanLine;

	return framebuffer;
	
}



EFI_FILE* LoadFile(EFI_FILE* Directory, CHAR16* Path, EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable){
	EFI_FILE* LoadedFile;

	EFI_LOADED_IMAGE_PROTOCOL* LoadedImage;
	SystemTable->BootServices->HandleProtocol(ImageHandle, &gEfiLoadedImageProtocolGuid, (void**)&LoadedImage);

	EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* FileSystem;
	SystemTable->BootServices->HandleProtocol(LoadedImage->DeviceHandle, &gEfiSimpleFileSystemProtocolGuid, (void**)&FileSystem);

	if (Directory == NULL){
		FileSystem->OpenVolume(FileSystem, &Directory);
	}

	EFI_STATUS s = Directory->Open(Directory, &LoadedFile, Path, EFI_FILE_MODE_READ, EFI_FILE_READ_ONLY);
	if (s != EFI_SUCCESS){
		return NULL;
	}
	return LoadedFile;

}

PSF1_FONT* LoadPSF1Font(EFI_FILE* Directory, CHAR16* Path, EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable)
{
	EFI_FILE* font = LoadFile(Directory, Path, ImageHandle, SystemTable);
	if (font == NULL) return NULL;

	PSF1_HEADER* fontHeader;
	SystemTable->BootServices->AllocatePool(EfiLoaderData, sizeof(PSF1_HEADER), (void**)&fontHeader);
	UINTN size = sizeof(PSF1_HEADER);
	font->Read(font, &size, fontHeader);

	if (fontHeader->magic[0] != PSF1_MAGIC0 || fontHeader->magic[1] != PSF1_MAGIC1){
		return NULL;
	}

	UINTN glyphBufferSize = fontHeader->charsize * 256;
	if (fontHeader->mode == 1) { //512 glyph mode
		glyphBufferSize = fontHeader->charsize * 512;
	}

	void* glyphBuffer;
	{
		font->SetPosition(font, sizeof(PSF1_HEADER));
		SystemTable->BootServices->AllocatePool(EfiLoaderData, glyphBufferSize, (void**)&glyphBuffer);
		font->Read(font, &glyphBufferSize, glyphBuffer);
	}

	PSF1_FONT* finishedFont;
	SystemTable->BootServices->AllocatePool(EfiLoaderData, sizeof(PSF1_FONT), (void**)&finishedFont);
	finishedFont->psf1_Header = fontHeader;
	finishedFont->glyphBuffer = glyphBuffer;
	return finishedFont;

}


EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_STATUS Status;
 
    /* Store the system table for future use in other functions */
 
    InitializeLib(ImageHandle, SystemTable);

    /* Say hi */
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Loading...\r\n"); // EFI Applications use Unicode and CRLF, a la Windows

    EFI_FILE* Kernel = LoadFile(NULL, L"uk.exe", ImageHandle, SystemTable);
	if (Kernel == NULL){
		Print(L"Could not load kernel \n\r");
	}
	else{
		Print(L"Kernel Loaded Successfully \n\r");
	}
    
    IMAGE_DOS_HEADER dosHeader;
    IMAGE_NT_HEADERS64 NtImageHeaders;

    UINTN FileInfoSize;
	EFI_FILE_INFO* FileInfo;
	Kernel->GetInfo(Kernel, &gEfiFileInfoGuid, &FileInfoSize, NULL);
	SystemTable->BootServices->AllocatePool(EfiLoaderData, FileInfoSize, (void**)&FileInfo);
	Kernel->GetInfo(Kernel, &gEfiFileInfoGuid, &FileInfoSize, (void**)&FileInfo);
    UINTN size = sizeof(dosHeader);
	Kernel->Read(Kernel, &size, &dosHeader);
    Kernel->SetPosition(Kernel, dosHeader.e_lfanew);
    size = sizeof(NtImageHeaders);
    Kernel->Read(Kernel,&size,&NtImageHeaders);

    if (NtImageHeaders.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        Print(L"UK.EXE format is bad\n");
        return 0;
    }

    if (NtImageHeaders.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) {
        Print(L"Error UK.EXE must be compiled for x64\n");
    }

    //Kernel->SetPosition(Kernel,NtImageHeaders.OptionalHeader.SizeOfHeaders - (sizeof(IMAGE_SECTION_HEADER) * NtImageHeaders.FileHeader.NumberOfSections)); 
    //Kernel->SetPosition(Kernel,0x01c0); // ugly hack
    //Print(L"Section table starts at 0x%x\n",NtImageHeaders.OptionalHeader.SizeOfHeaders - (sizeof(IMAGE_SECTION_HEADER) * NtImageHeaders.FileHeader.NumberOfSections));

    Print(L"%d sections\n",NtImageHeaders.FileHeader.NumberOfSections);

    IMAGE_SECTION_HEADER* p_ImageSectionHeaders;
    size = sizeof(IMAGE_SECTION_HEADER) * NtImageHeaders.FileHeader.NumberOfSections;
    SystemTable->BootServices->AllocatePool(EfiLoaderData,sizeof(IMAGE_SECTION_HEADER) * NtImageHeaders.FileHeader.NumberOfSections, (void*)&p_ImageSectionHeaders);

    Kernel->Read(Kernel,&size,p_ImageSectionHeaders);
    

    // dump the sections to the screen for debugging.
    // this will crash if a section name is 8 characters or more.
    for (int i = 0; i < NtImageHeaders.FileHeader.NumberOfSections;i++) {
        Print(L"Section %a at 0x%x\n",p_ImageSectionHeaders[i].Name,p_ImageSectionHeaders[i].VirtualAddress + NtImageHeaders.OptionalHeader.ImageBase);
    }
    void *pSectionData;
    // fixme this loads all sections including debug information and other stuff
    // that should not be loaded into ram.
    for (int i = 0; i < NtImageHeaders.FileHeader.NumberOfSections;i++) {
        int pages = (p_ImageSectionHeaders[i].Misc.VirtualSize + 0x1000 - 1) / 0x1000;
        void* pSectionAddress = (void*) NtImageHeaders.OptionalHeader.ImageBase + p_ImageSectionHeaders[i].VirtualAddress;
        SystemTable->BootServices->AllocatePages(AllocateAddress, EfiLoaderData, pages, pSectionAddress);
        Kernel->SetPosition(Kernel,p_ImageSectionHeaders[i].PointerToRawData);
        size =  p_ImageSectionHeaders[i].SizeOfRawData;
        Kernel->Read(Kernel,&size,pSectionAddress);
    }

    Print(L"Kernel Loaded Successfully\n");
    int ( __attribute__((ms_abi)) *Kernel_Main)(KERNEL_PARAMETER_BLOCK *kParams) =  (int __attribute__((ms_abi)) (*)(KERNEL_PARAMETER_BLOCK *kParams)) (uint64_t) NtImageHeaders.OptionalHeader.ImageBase + NtImageHeaders.OptionalHeader.AddressOfEntryPoint;

    KERNEL_PARAMETER_BLOCK kParams; 

    framebuffer = InitializeGOP();
    kParams.fb = framebuffer;
    PSF1_FONT* newFont = LoadPSF1Font(NULL, L"zap-light16.psf", ImageHandle, SystemTable);
	if (newFont == NULL){
		Print(L"Font is not valid or is not found\n\r");
        while(1);
	}
	else
	{
		Print(L"Font found. char size = %d\n\r", newFont->psf1_Header->charsize);
        kParams.console_font = newFont;
	}

    Print(L"Framebuffer Base: 0x%x\n\rSize: 0x%x\n\rWidth: %d\n\rHeight: %d\n\rPixelsPerScanline: %d\n\r", 
        kParams.fb.BaseAddress,
        kParams.fb.BufferSize,
        kParams.fb.Width,
        kParams.fb.Height,
        kParams.fb.PixelsPerScanLine);

	uint32_t DescriptorVersion;
	uint64_t mapKey;
	kParams.mMap = NULL;
    SystemTable->BootServices->GetMemoryMap(&kParams.mMapSize,kParams.mMap,&mapKey,&kParams.mMapDescSize,&DescriptorVersion);
	SystemTable->BootServices->AllocatePool(EfiLoaderData,kParams.mMapSize,(void**)&kParams.mMap);
	SystemTable->BootServices->GetMemoryMap(&kParams.mMapSize,kParams.mMap,&mapKey,&kParams.mMapDescSize,&DescriptorVersion);

	Print(L"Memory Descriptor Count %x\n",kParams.mMapSize / kParams.mMapDescSize);

	//SystemTable->BootServices->ExitBootServices(ImageHandle,mapKey);

    int kernel_return_value = Kernel_Main(&kParams);

    Print(L"Kernel returned %d\n",kernel_return_value);

    while(1);

    return 0;
}

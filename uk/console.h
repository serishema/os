#pragma once

#include <stdint.h>
//
//typedef struct {
//	void* BaseAddress;
//	uint64_t BufferSize;
//	unsigned int Width;
//	unsigned int Height;
//	unsigned int PixelsPerScanLine;
//} Framebuffer;
#include "..\gnu-efi\boot\bootparams.h"

extern void InitConsole(Framebuffer* fb_ptr, PSF1_FONT* font);
extern void ClearConsole(uint32_t clearColor);

extern void kprint(const char* str);
extern void kprint_hexstring(uint64_t value);
extern void kprint_uint(uint64_t value);
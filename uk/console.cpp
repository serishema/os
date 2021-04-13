/* console.cpp - Early console for kernel debugging. 
                 this is used until the user mode IO server io.exe is 
				 started.
*/
#include <stdint.h>
#include "../gnu-efi/boot/bootparams.h"
#include "console.h"

Framebuffer* fb;
PSF1_FONT* PSF1_Font;

unsigned int cursorx = 0;
unsigned int cursory = 0;

void kprint_hexstring(uint64_t value) {
	char hexTo_StringOutput[128];
	uint64_t* valPtr = &value;
	uint8_t* ptr;
	uint8_t tmp;
	uint8_t size = 8 * 2 - 1;
	for (uint8_t i = 0; i < size; i++) {
		ptr = ((uint8_t*)valPtr + i);
		tmp = ((*ptr & 0xF0) >> 4);
		hexTo_StringOutput[size - (i * 2 + 1)] = tmp + (tmp > 9 ? 55 : '0');
		tmp = ((*ptr & 0x0F));
		hexTo_StringOutput[size - (i * 2)] = tmp + (tmp > 9 ? 55 : '0');
	}
	hexTo_StringOutput[size + 1] = 0;
	kprint(hexTo_StringOutput);
}

void kprint_uint(uint64_t value) {
	char uintTo_StringOutput[128];
	uint8_t size;
	uint64_t sizeTest = value;
	while (sizeTest / 10 > 0) {
		sizeTest /= 10;
		size++;
	}

	uint8_t index = 0;
	while (value / 10 > 0) {
		uint8_t remainder = value % 10;
		value /= 10;
		uintTo_StringOutput[size - index] = remainder + '0';
		index++;
	}
	uint8_t remainder = value % 10;
	uintTo_StringOutput[size - index] = remainder + '0';
	uintTo_StringOutput[size + 1] = 0;
	kprint(uintTo_StringOutput);
}


//
//static void PrintConsoleVars() {
//	PrintSerial("fb pointer: ");
//	print_hstring((uint64_t)fb->BaseAddress);
//	PrintSerial("\n");
//	PrintSerial("cursor x: ");
//	print_hstring((uint64_t)cursorx);
//	PrintSerial("\n");
//	PrintSerial("cursor y: ");
//	print_hstring((uint64_t)cursory);
//	PrintSerial("\n");
//	PrintSerial("Font ptr: ");
//	print_hstring((uint64_t)PSF1_Font);
//
//}

void InitConsole(Framebuffer* fb_ptr,PSF1_FONT *font) {
	fb = fb_ptr;
	cursorx = 0;
	cursory = 0;
	PSF1_Font = font;
	//PrintConsoleVars();
}

void ClearConsole(uint32_t clearColor) {
	uint32_t* fbptr = (uint32_t*) fb->BaseAddress;
	for (int i = 0; i < fb->Height; i++) {
		for (int j = 0; j < fb->Width; j++) {
			fbptr[(i * fb->Width) + j] = clearColor;
		}
	}
}

static void PutPixel(uint32_t x, uint32_t y, uint32_t color) {
	uint32_t* fb_ptr = (uint32_t*) fb->BaseAddress;

	fb_ptr[x + (y * fb->Width)] = color;
}

static void PutChar(char chr, unsigned int xOff, unsigned int yOff,uint32_t Colour)
{
	unsigned int* pixPtr = (unsigned int*)fb->BaseAddress;
	char* fontPtr = (char*)PSF1_Font->glyphBuffer + (chr * PSF1_Font->psf1_Header->charsize);
	for (unsigned long y = yOff; y < yOff + 16; y++) {
		for (unsigned long x = xOff; x < xOff + 8; x++) {
			if ((*fontPtr & (0b10000000 >> (x - xOff))) > 0) {
				*(unsigned int*)(pixPtr + x + (y * fb->PixelsPerScanLine)) = Colour;
			}

		}
		fontPtr++;
	}
}

// scrolls the console by 1 line.
static void ScrollConsole() {
	uint32_t* p_dest = (uint32_t*)fb->BaseAddress;
	uint32_t* p_src = p_dest + fb->Width;
	for (int i = 0; i < fb->Height; i++) {
			for (int j = 0; j < fb->Width; j++) {
				*p_dest = *p_src;
				*p_src = 0x0;
				p_dest++;
				p_src++;
			}
		
	}
}


static void PutChar(char chr) {
	if (cursory > 40*16) {
		ScrollConsole();
		cursory -= 16;
		cursorx = 0;
	}
	if (chr != '\n') {
		PutChar(chr, cursorx, cursory, 0xffffffff);
		cursorx += 8;
		if (cursorx + 8 > fb->Width) {
			cursorx = 0;
			cursory += 16;
		}
	}
	else {
		cursorx = 0;
		cursory += 16;
	}
}


void kprint(const char* str)
{
	//PrintConsoleVars();
	char* chr = (char*)str;
	while (*chr != 0) {
		PutChar(*chr);
		chr++;
	}
}
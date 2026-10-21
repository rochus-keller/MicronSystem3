/* mkimage: make the linked ARMv7 ELF executable bootable.
   Usage: mkimage <in.elf> <out.elf> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char* img;
static long len;

static unsigned u32(long o)
{
	return img[o] | (img[o+1] << 8) | (img[o+2] << 16) | ((unsigned)img[o+3] << 24);
}

static unsigned u16(long o)
{
	return img[o] | (img[o+1] << 8);
}

static void put32(long o, unsigned v)
{
	img[o] = v; img[o+1] = v >> 8; img[o+2] = v >> 16; img[o+3] = v >> 24;
}

static void fail(const char* msg, const char* arg)
{
	fprintf(stderr, "mkimage: %s %s\n", msg, arg ? arg : "");
	exit(1);
}

int main(int argc, char** argv)
{
	static const unsigned char marker[8] = { 0x52,0x43,0x49,0x4D, 0x42,0x54,0x53,0x4E };
	FILE* f;
	long at, i, phoff, phentsize, phnum, segOff = 0, segVaddr = 0;
	int found = 0;
	unsigned end = 0, boot;

	if( argc != 3 )
	{
		fprintf(stderr, "usage: mkimage <in.elf> <out.elf>\n");
		return 1;
	}
	f = fopen(argv[1], "rb");
	if( f == 0 )
		fail("cannot open", argv[1]);
	fseek(f, 0, SEEK_END);
	len = ftell(f);
	fseek(f, 0, SEEK_SET);
	img = malloc(len > 0 ? len : 1);
	if( img == 0 || fread(img, 1, len, f) != (size_t)len )
		fail("cannot read", argv[1]);
	fclose(f);

	if( len < 52 || memcmp(img, "\177ELF", 4) != 0 )
		fail("not an ELF file:", argv[1]);
	phoff = u32(28);
	phentsize = u16(42);
	phnum = u16(44);

	for( at = 0; at + 12 <= len; at++ )
		if( memcmp(img + at, marker, 8) == 0 )
			break;
	if( at + 12 > len )
		fail("no boot marker found in", argv[1]);

	for( i = 0; i < phnum; i++ )
	{
		const long p = phoff + i * phentsize;
		const unsigned type = u32(p), off = u32(p + 4), vaddr = u32(p + 8);
		const unsigned filesz = u32(p + 16), memsz = u32(p + 20);
		if( p + 32 > len )
			fail("truncated program header table in", argv[1]);
		if( !found && off <= (unsigned)at && (unsigned)at < off + filesz )
		{
			segOff = off;
			segVaddr = vaddr;
			found = 1;
		}
		if( type == 1 && vaddr + memsz > end ) /* PT_LOAD */
			end = vaddr + memsz;
	}
	if( !found )
		fail("the boot marker is not in a loadable segment", 0);

	boot = segVaddr + (at - segOff) - 4; /* the branch in front of the marker, see boot.s */
	end = (end + 0xfff) & ~0xfffu;
	put32(24, boot);    /* e_entry */
	put32(at + 8, end); /* imgend in boot.s */

	f = fopen(argv[2], "wb");
	if( f == 0 || fwrite(img, 1, len, f) != (size_t)len || fclose(f) != 0 )
		fail("cannot write", argv[2]);
	printf("entry point of %s at %08X, image end %08X\n", argv[2], boot, end);
	return 0;
}

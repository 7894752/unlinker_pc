/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef R_IMAGE_TYPES_H
#define R_IMAGE_TYPES_H

enum GfxImageFileFlags
{
	IMG_FLAG_NOPICMIP = 0x1,
	IMG_FLAG_NOMIPMAPS = 0x2,
	IMG_FLAG_CUBEMAP = 0x4,
	IMG_FLAG_VOLMAP = 0x8,
	IMG_FLAG_DYNAMIC = 0x10000,
	IMG_FLAG_RENDER_TARGET = 0x20000,
	IMG_FLAG_SYSTEMMEM = 0x40000
};

enum GfxImageFileFormat
{
	IMG_FORMAT_BITMAP_RGBA = 1,
	IMG_FORMAT_BITMAP_RGB = 2,
	IMG_FORMAT_BITMAP_LUMINANCE_ALPHA = 3,
	IMG_FORMAT_BITMAP_LUMINANCE = 4,
	IMG_FORMAT_BITMAP_ALPHA = 5,
	IMG_FORMAT_WAVELET_RGBA = 6,
	IMG_FORMAT_WAVELET_RGB = 7,
	IMG_FORMAT_WAVELET_LUMINANCE_ALPHA = 8,
	IMG_FORMAT_WAVELET_LUMINANCE = 9,
	IMG_FORMAT_WAVELET_ALPHA = 10,
	IMG_FORMAT_DXT1 = 11,
	IMG_FORMAT_DXT3 = 12,
	IMG_FORMAT_DXT5 = 13,
	IMG_FORMAT_RGB565 = 15,
	IMG_FORMAT_RGB5A3 = 16
};

struct GfxImageFileHeader
{
	char tag[3];
	unsigned char version;
	unsigned char format;
	unsigned char flags;
	short dimensions[3];
	int fileSizeForPicmip[4];
};

#endif

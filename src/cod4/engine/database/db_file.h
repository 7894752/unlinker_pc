/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DB_FILE_H
#define DB_FILE_H

enum
{
	XFILE_BLOCK_TEMP = 0,
	XFILE_BLOCK_RUNTIME_BEGIN = 1,
	XFILE_BLOCK_RUNTIME = 1,
	XFILE_BLOCK_LARGE_RUNTIME = 2,
	XFILE_BLOCK_PHYSICAL_RUNTIME = 3,
	XFILE_BLOCK_RUNTIME_END = 4,
	XFILE_BLOCK_VIRTUAL = 4,
	XFILE_BLOCK_LARGE = 5,
	XFILE_BLOCK_PHYSICAL = 6,
	XFILE_BLOCK_VERTEX = 7,
	XFILE_BLOCK_INDEX = 8,
	MAX_XFILE_COUNT = 9,
};

struct XFile
{
	unsigned int size;
	unsigned int externalSize;
	unsigned int blockSize[MAX_XFILE_COUNT];
};

#endif

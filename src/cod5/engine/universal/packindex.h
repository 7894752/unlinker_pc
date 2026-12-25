/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef PACKINDEX_H
#define PACKINDEX_H

struct PackIndexHeader
{
	unsigned int magic;
	unsigned int version;
	unsigned int count;
	unsigned int totalSize;
	unsigned int flags;
};

struct PackIndexEntry
{
	unsigned int hash;
	unsigned int offset;
	unsigned int size;
};

struct PackIndex
{
	const char *name;
	PackIndexHeader header;
	PackIndexEntry *entries;
};

#endif

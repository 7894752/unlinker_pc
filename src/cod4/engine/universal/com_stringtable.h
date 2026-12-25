/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COM_STRINGTABLE_H
#define COM_STRINGTABLE_H

struct StringTable
{
	const char *name;
	int columnCount;
	int rowCount;
	const char **values;
};

#endif

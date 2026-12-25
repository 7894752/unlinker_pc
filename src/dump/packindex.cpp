/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifdef GAME_COD5

#include "engine.h"
#include "core/dump.h"
#include "binary_util.h"

// The table of contents of the pack file with the streamed sounds. The linker takes it as it is
DUMP_ASSET( ASSET_TYPE_PACK_INDEX, PackIndex )
{
	BinaryWriter file;
	file.WriteBytes( &asset->header, sizeof( asset->header ) );
	file.WriteBytes( asset->entries, asset->header.count * sizeof( PackIndexEntry ) );
	return context.WriteData( asset->name, file.Data(), file.Size() );
}

#endif

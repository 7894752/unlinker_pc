/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "core/dump.h"

DUMP_ASSET( ASSET_TYPE_RAWFILE, RawFile )
{
	const std::span< const char > content = Elements( asset->buffer, asset->len );
	return context.WriteData( asset->name, content.data(), content.size() );
}

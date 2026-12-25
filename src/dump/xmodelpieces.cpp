/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "binary_util.h"
#include "core/dump.h"

#include <string>

DUMP_ASSET( ASSET_TYPE_XMODELPIECES, XModelPieces )
{
	constexpr int16_t FILE_VERSION = 1;

	BinaryWriter file;
	file.WriteI16( FILE_VERSION );
	file.WriteI16( static_cast< int16_t >( asset->numpieces ) );
	for ( const XModelPiece &piece : Elements( asset->pieces, asset->numpieces ) )
	{
		file.WriteCString( AssetName( piece.model ) );
		file.WriteBytes( piece.offset, sizeof( piece.offset ) );
	}
	return context.WriteData( std::string( "xmodelpieces/" ) + asset->name, file.Data(), file.Size() );
}

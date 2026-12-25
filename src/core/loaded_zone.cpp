/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "loaded_zone.h"
#include "hash.h"
#include "text.h"

#include <algorithm>
#include <cstring>

namespace
{
	void CheckLists( const XAssetList &list )
	{
		if ( list.assetCount < 0 || ( list.assetCount > 0 && !list.assets ) )
			DB_Fail( "the asset list is damaged" );
		if ( list.stringList.count < 0 || ( list.stringList.count > 0 && !list.stringList.strings ) )
			DB_Fail( "the list of script strings is damaged" );
	}

	// Lists the entries of the asset list first, in their order and with the type given there (ASSET_TYPE_CLIPMAP_PVS), then the
	// assets that were only found inside others
	std::vector< ZoneAsset > CollectAssets( const ZoneContents &contents )
	{
		std::vector< ZoneAsset > assets;
		std::vector< int > newPlaces( contents.assets.size(), -1 );
		const auto add = [&]( int place, XAssetType type, bool topLevel )
		{
			if ( newPlaces[place] >= 0 )
				return;
			newPlaces[place] = static_cast< int >( assets.size() );
			XAssetHeader header = {};
			header.data = contents.assets[place].header;
			assets.push_back( { type, header, topLevel, {} } );
		};

		for ( int i = 0; i < contents.assetList->assetCount; ++i )
		{
			const XAsset &entry = contents.assetList->assets[i];
			const auto asset = contents.assetOfHeader.find( entry.header.data );
			if ( asset != contents.assetOfHeader.end() )
				add( asset->second, entry.type, true );
		}
		for ( size_t i = 0; i < contents.assets.size(); ++i )
			add( static_cast< int >( i ), contents.assets[i].type, false );

		for ( size_t i = 0; i < contents.assets.size(); ++i )
		{
			for ( const int used : contents.assets[i].uses )
				assets[newPlaces[i]].uses.push_back( newPlaces[used] );
		}
		return assets;
	}

	// linker_pc ends every asset list with a raw file that holds the errors of the run. Its name is the one that the fastfile had then, without
	// a folder and an extension
	int FindErrorLog( const std::vector< ZoneAsset > &assets )
	{
		const auto listEnd = std::ranges::find( assets, false, &ZoneAsset::topLevel );
		if ( listEnd == assets.begin() || std::prev( listEnd )->type != ASSET_TYPE_RAWFILE )
			return -1;
		const char *name = std::prev( listEnd )->header.rawfile->name;
		return name && name[0] && !std::strpbrk( name, ",./\\" ) ? static_cast< int >( listEnd - assets.begin() ) - 1 : -1;
	}

	// a map says for which game it was made, other zones follow the naming rule of the games
	bool IsMultiplayerZone( std::string_view zoneName, const std::vector< ZoneAsset > &assets )
	{
		const std::string name = ToLower( zoneName );
		if ( name.starts_with( "mp_" ) || name.ends_with( "_mp" ) || name.find( "_mp_" ) != std::string::npos )
			return true;
		return std::ranges::any_of( assets, []( const ZoneAsset &asset ) { return asset.type == ASSET_TYPE_CLIPMAP_PVS || asset.type == ASSET_TYPE_GAMEWORLD_MP; } );
	}

	uint64_t HashZone( const ZoneFile &file )
	{
		return HashBytes( file.data.data(), file.data.size(), HashBytes( &file.header, sizeof( file.header ) ) );
	}
}

const char *LoadedZone::GetScriptString( unsigned int index ) const
{
	const ScriptStringList &list = assetList->stringList;
	return index < static_cast< unsigned int >( list.count ) && list.strings[index] ? list.strings[index] : "";
}

bool LoadedZone::LocatePointer( const void *ptr, int &outBlock, uint32_t &outOffset ) const
{
	const auto block = std::ranges::find_if( blocks, [&]( const ZoneMemory &memory ) { return memory.Contains( ptr ); } );
	if ( block == blocks.end() )
		return false;
	outBlock = static_cast< int >( block - blocks.begin() );
	outOffset = static_cast< uint32_t >( static_cast< const unsigned char * >( ptr ) - block->Data() );
	return true;
}

void DB_LoadFastFile( const std::filesystem::path &path, LoadedZone &outZone, bool forComparison )
{
	ZoneFile file = DB_ReadZoneFile( path );
	outZone.filePath = path;
	outZone.zoneName = NarrowText( path.stem().native(), '_' );
	outZone.fileSize = file.fileSize;
	outZone.version = file.version;
	outZone.header = file.header;

	ZoneContents contents = DB_ReadZone( file, outZone.blocks, forComparison );
	CheckLists( *contents.assetList );
	outZone.assetList = contents.assetList;
	outZone.allAssets = CollectAssets( contents );
	outZone.unsavedAssets = std::move( contents.unsavedAssets );
	outZone.runtimeArrays = contents.runtimeArrays;
	outZone.errorLog = FindErrorLog( outZone.allAssets );
	outZone.isMultiplayer = IsMultiplayerZone( outZone.zoneName, outZone.allAssets );

	if ( forComparison )
	{
		outZone.hash = HashZone( file );
		for ( const ByteRange &bytes : contents.undefinedBytes )
			std::memset( &file.data[bytes.start], 0, bytes.size );
		outZone.hashOfDefinedBytes = HashZone( file );
	}
}

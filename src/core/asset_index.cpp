/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_index.h"
#include "text.h"

AssetIndex::AssetIndex( const LoadedZone &zone )
{
	for ( size_t i = 0; i < zone.allAssets.size(); ++i )
	{
		const ZoneAsset &asset = zone.allAssets[i];
		if ( !IsStub( asset ) )
			m_byName[asset.type].emplace( AssetKey( DB_GetXAssetHeaderName( asset.type, &asset.header ) ), static_cast< int >( i ) );
	}
}

int AssetIndex::Find( int type, std::string_view name ) const
{
	if ( type < 0 || type >= ASSET_TYPE_COUNT )
		return -1;
	name = WithoutStubMark( name );
	if ( type == ASSET_TYPE_WEAPON && ( StartsWithNoCase( name, "mp/" ) || StartsWithNoCase( name, "sp/" ) ) )
		name.remove_prefix( 3 );
	auto it = m_byName[type].find( AssetKey( name ) );
	return it == m_byName[type].end() ? -1 : it->second;
}

bool IsStub( const ZoneAsset &asset )
{
	return DB_GetXAssetHeaderName( asset.type, &asset.header )[0] == ',';
}

bool IsMap( const ZoneAsset &asset )
{
	return asset.type == ASSET_TYPE_CLIPMAP || asset.type == ASSET_TYPE_CLIPMAP_PVS;
}

MaterialName SplitMaterialName( std::string_view name )
{
	for ( std::string_view folder : { "mc/", "wc/", "m/", "w/" } )
	{
		if ( name.starts_with( folder ) )
			return { name.substr( 0, folder.size() ), name.substr( folder.size() ) };
	}
	return { {}, name };
}

std::string_view TextOfRawFile( const RawFile &file )
{
	return file.buffer && file.len > 0 ? std::string_view( file.buffer, static_cast< size_t >( file.len ) ) : std::string_view();
}

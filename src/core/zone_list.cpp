/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "zone_list.h"
#include "asset_uses.h"
#include "character_list.h"
#include "lost_names.h"
#include "text.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <set>
#include <utility>

namespace
{
	// the linker leaves these types out of its asset lists
	bool IsInAssetLists( int type )
	{
		return type != ASSET_TYPE_SOUND && type != ASSET_TYPE_LOCALIZE_ENTRY && type != ASSET_TYPE_STRINGTABLE && type != ASSET_TYPE_XMODELPIECES
			&& type != ASSET_TYPE_CLIPMAP_PVS;
	}

	std::string RawFileOfForeignAsset( const LoadedZone &zone, const ZoneAsset &asset )
	{
		std::string name( WithoutStubMark( DB_GetXAssetHeaderName( asset.type, &asset.header ) ) );
		if ( asset.type == ASSET_TYPE_WEAPON )
			name = WeaponFolder( zone, *asset.header.weapon ) + "/" + name;
		return RawFileOfLine( { asset.type, name } );
	}

	// The assets of other fastfiles that need a line before the "ignore" lines. The linker loads them from their raw files, so an asset
	// without its file gets no line
	std::vector< int > EarlyAssetsWithFile( const LoadedZone &zone, const AssetIndex &index, const OutputFolder &out )
	{
		std::vector< int > assets = FindEarlyAssets( zone, index );
		std::erase_if( assets, [&]( int asset )
		{
			const std::string file = RawFileOfForeignAsset( zone, zone.allAssets[asset] );
			return file.empty() || out.FindRawFile( file ).empty();
		} );
		return assets;
	}

	// The linker loads the materials of other fastfiles, too, and keeps their technique sets. When the output folder does not have the file of
	// such a material, the technique sets that no other material names need lines instead
	std::vector< int > TechniqueSetsWithoutMaterial( const LoadedZone &zone, const AssetIndex &index, const OutputFolder &out )
	{
		bool isFileMissing = false;
		std::vector< bool > hasMaterial( zone.allAssets.size() );
		const auto find = [&]( const std::vector< AssetName > &names )
		{
			for ( const AssetName &used : names )
			{
				if ( const int asset = index.Find( used.type, used.name ); asset >= 0 )
					hasMaterial[asset] = true;
			}
		};
		for ( const ZoneAsset &asset : zone.allAssets )
		{
			if ( IsMap( asset ) )
				return {};	// a map also loads materials that it does not use in the end
			if ( asset.type != ASSET_TYPE_MATERIAL )
				continue;
			if ( IsStub( asset ) )
			{
				const std::string techniqueSet = TechniqueSetInFile( out, WithoutStubMark( asset.header.material->info.name ) );
				isFileMissing |= techniqueSet.empty();
				find( TechniqueSetsOfMaterial( techniqueSet ) );
				continue;
			}
			find( AssetsUsedByName( zone, index, asset ) );
			for ( int used : asset.uses )
				hasMaterial[used] = true;
		}
		if ( !isFileMissing )
			return {};

		constexpr std::string_view SHADER_MODEL_2 = "sm2/";		// Call of Duty 4 loads these together with those of shader model 3
		std::vector< int > sets;
		for ( size_t i = 0; i < zone.allAssets.size(); ++i )
		{
			const ZoneAsset &asset = zone.allAssets[i];
			if ( asset.type != ASSET_TYPE_TECHNIQUE_SET || !asset.topLevel || hasMaterial[i] || IsStub( asset ) )
				continue;
			const std::string_view name = asset.header.techniqueSet->name;
			if ( !name.starts_with( SHADER_MODEL_2 ) || index.Find( asset.type, name.substr( SHADER_MODEL_2.size() ) ) < 0 )
				sets.push_back( static_cast< int >( i ) );
		}
		return sets;
	}
}

std::string TechniqueSetInFile( const OutputFolder &out, std::string_view material )
{
	constexpr size_t HEADER_SIZE = 64;
	constexpr size_t TECHNIQUE_SET_NAME = 52;	// offset of the offset of the name

	const MaterialName name = SplitMaterialName( material );
	const std::string file = out.ReadRawFile( "materials/" + std::string( name.file ) );
	if ( file.size() < HEADER_SIZE )
		return {};
	uint32_t techniqueSet;
	std::memcpy( &techniqueSet, file.data() + TECHNIQUE_SET_NAME, sizeof( techniqueSet ) );
	if ( techniqueSet >= file.size() )
		return {};
	std::string prefix( name.folder );
	std::replace( prefix.begin(), prefix.end(), '/', '_' );
	return prefix + ( file.c_str() + techniqueSet );
}

std::string AssetLine( int assetType, std::string_view name )
{
	return std::string( g_assetNames[assetType] ) + "," + std::string( name );
}

std::string RawFileOfLine( const AssetName &line )
{
	switch ( line.type )
	{
	case ASSET_TYPE_RAWFILE:
		return line.name;
	case ASSET_TYPE_FX:
		return "fx/" + line.name + ".efx";
	case ASSET_TYPE_XANIMPARTS:
		return "xanim/" + line.name;
	case ASSET_TYPE_XMODEL:
		return "xmodel/" + line.name;
	case ASSET_TYPE_MATERIAL:
		return "materials/" + std::string( SplitMaterialName( line.name ).file );
	case ASSET_TYPE_WEAPON:
		return "weapons/" + line.name;
	case ASSET_TYPE_LOCALIZE_ENTRY:
		return "localizedstrings/" + line.name + ".str";
	default:
		return {};
	}
}

std::string JoinLines( const std::vector< std::string > &lines )
{
	std::string text;
	for ( const std::string &line : lines )
		text += line + "\n";
	return text;
}

ZoneList::ZoneList( const LoadedZone &zone, const AssetIndex &index, EffectOrder &effectOrder, const OutputFolder &out )
	: m_zone( zone )
	, m_index( index )
	, m_earlyAssets( EarlyAssetsWithFile( zone, index, out ) )
	, m_roles( FindListRoles( zone, index, effectOrder, m_earlyAssets ) )
	, m_lines( zone.allAssets.size() )
{
	for ( int effect : FindEffectsWithLine( zone, m_roles ) )
		m_roles[effect].needsLine = true;
	for ( int techniqueSet : TechniqueSetsWithoutMaterial( zone, index, out ) )
		m_roles[techniqueSet].needsLine = true;
	m_included = FindIncludedAssets( zone, m_roles );

	for ( int early : m_earlyAssets )
	{
		const ZoneAsset &asset = zone.allAssets[early];
		if ( m_roles[early].needsLine )
			m_lines[early].push_back( AssetLine( asset.type, WithoutStubMark( DB_GetXAssetHeaderName( asset.type, &asset.header ) ) ) );
	}
}

void ZoneList::BeginAsset( int asset )
{
	m_place = m_roles[asset].needsLine ? asset : -1;
}

void ZoneList::BeginGroup( int assetType )
{
	m_place = -1;
	for ( size_t i = 0; i < m_zone.allAssets.size() && m_place < 0; ++i )
	{
		if ( m_roles[i].needsLine && m_zone.allAssets[i].type == assetType )
			m_place = static_cast< int >( i );
	}
}

void ZoneList::AddLine( std::string_view type, std::string_view arg )
{
	int place = m_place;
	if ( const int named = m_index.Find( DB_FindAssetTypeByName( std::string( type ).c_str() ), arg ); named >= 0 )
		place = m_roles[named].needsLine ? named : -1;
	if ( place >= 0 )
		AddLineAt( place, type, arg );
}

void ZoneList::AddLineAt( int asset, std::string_view type, std::string_view arg )
{
	std::string line = std::string( type ) + "," + std::string( arg );
	std::vector< std::string > &lines = m_lines[asset];
	if ( std::find( lines.begin(), lines.end(), line ) == lines.end() )
		lines.push_back( std::move( line ) );
}

void ZoneList::AddDefaultLine()
{
	if ( m_place < 0 )
		return;
	const ZoneAsset &asset = m_zone.allAssets[m_place];
	const std::string_view name = DB_GetXAssetHeaderName( asset.type, &asset.header );
	CharacterList list;
	if ( m_roles[m_place].isCharacterList && ReadCharacterList( asset, list ) )
		m_lines[m_place].push_back( AssetLine( list.listedAs.type, list.listedAs.name ) );
	else if ( !name.empty() )
		m_lines[m_place].push_back( AssetLine( asset.type, name ) );
}

bool ZoneList::Write( OutputFolder &out, const std::vector< std::string > &lastLines, IgnoreLists &outIgnoreLists ) const
{
	const std::vector< std::string > assetList = AssetList();
	if ( !WriteIgnoreLists( out, m_zone, m_index, assetList, outIgnoreLists ) )
		return false;

	size_t earlyEnd = m_earlyAssets.empty() ? 0 : m_earlyAssets.back() + 1;
	while ( earlyEnd > 0 && !m_roles[earlyEnd - 1].needsLine )	// the asset that brought the last one along
		++earlyEnd;
	std::vector< std::string > zoneList;
	for ( size_t i = 0; i < earlyEnd; ++i )
		zoneList.insert( zoneList.end(), m_lines[i].begin(), m_lines[i].end() );
	zoneList.insert( zoneList.end(), outIgnoreLists.lines.begin(), outIgnoreLists.lines.end() );

	const std::string includeName = m_zone.zoneName + "_include";
	std::vector< std::string > included;
	for ( int i = static_cast< int >( earlyEnd ); i < static_cast< int >( m_lines.size() ); ++i )
	{
		const bool isIncluded = i >= m_included.first && i < m_included.end;
		std::vector< std::string > &list = isIncluded ? included : zoneList;
		list.insert( list.end(), m_lines[i].begin(), m_lines[i].end() );
		if ( i + 1 == m_included.end && !included.empty() )
			zoneList.push_back( "include," + includeName );
	}
	zoneList.insert( zoneList.end(), lastLines.begin(), lastLines.end() );
	if ( !included.empty() && !out.WriteText( "zone_source/" + includeName + ".csv", JoinLines( included ) ) )
		return false;
	return out.WriteText( "zone_source/" + m_zone.zoneName + ".csv", JoinLines( zoneList ) )
		&& out.WriteText( ASSET_LIST_FOLDER + m_zone.zoneName + ".csv", JoinLines( assetList ) );
}

bool ZoneList::MissesEarlyAssets() const
{
	return m_earlyAssets.size() < FindEarlyAssets( m_zone, m_index ).size();
}

// Neither the pictures of the reflection probes and of water, nor the stand-in for a missing sound, nor the errors of the linker are in an
// asset list
bool ZoneList::IsMadeByLinker( const ZoneAsset &asset ) const
{
	switch ( asset.type )
	{
	case ASSET_TYPE_IMAGE:
		return asset.header.image->name[0] == '*' || asset.header.image->category == IMG_CATEGORY_WATER;
	case ASSET_TYPE_LOADED_SOUND:
		return !asset.header.loadSnd->sound.data;
#ifdef GAME_COD5
	case ASSET_TYPE_PHYSPRESET:
		// an empty one for an entity of the map that asks for it with a spawnflag; the presets from files always have a mass
		return asset.header.physPreset->mass == 0.0f;
#endif
	case ASSET_TYPE_RAWFILE:
		return m_zone.errorLog >= 0 && &asset == &m_zone.allAssets[m_zone.errorLog];
	default:
		return false;
	}
}

std::vector< std::string > ZoneList::AssetList() const
{
	std::map< int, std::set< std::string > > names;	// by type
	for ( size_t i = 0; i < m_zone.allAssets.size(); ++i )
	{
		const ZoneAsset &asset = m_zone.allAssets[i];
		if ( IsStub( asset ) || !IsInAssetLists( asset.type ) )
			continue;
		std::string name = AssetKey( DB_GetXAssetHeaderName( asset.type, &asset.header ) );
		if ( name.empty() && !m_lines[i].empty() )	// a table of impact effects has no name in the fastfile
			name = AssetKey( m_lines[i][0].substr( m_lines[i][0].find( ',' ) + 1 ) );
		if ( name.empty() || IsMadeByLinker( asset ) )
			continue;
		if ( asset.type == ASSET_TYPE_WEAPON && name != "none" )
			name = WeaponFolder( m_zone, *asset.header.weapon ) + "/" + name;
		CharacterList list;
		if ( m_roles[i].isCharacterList && ReadCharacterList( asset, list ) )
			names[list.listedAs.type].insert( list.listedAs.name );
		names[asset.type].insert( std::move( name ) );
	}

	std::vector< std::string > lines;
	for ( const auto &[type, namesOfType] : names )
	{
		for ( const std::string &name : namesOfType )
			lines.push_back( AssetLine( type, name ) );
	}
	return lines;
}

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump_context.h"
#include "character_list.h"
#include "text.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace
{
	// functions that a static object of a dumper registers before main() starts
	std::array< DumpFunction, ASSET_TYPE_COUNT > &Dumpers()
	{
		static std::array< DumpFunction, ASSET_TYPE_COUNT > dumpers = {};
		return dumpers;
	}

	std::vector< std::pair< int, DumpFlushFunction > > &GroupDumpers()
	{
		static std::vector< std::pair< int, DumpFlushFunction > > dumpers;
		return dumpers;
	}

	std::string CsvField( std::string_view text )
	{
		if ( text.find_first_of( ",\"\r\n" ) == std::string_view::npos )
			return std::string( text );
		std::string quoted = "\"";
		for ( char c : text )
		{
			if ( c == '"' )
				quoted += '"';
			quoted += c;
		}
		return quoted + "\"";
	}
}

DumpRegistration::DumpRegistration( int assetType, DumpFunction function )
{
	Dumpers()[assetType] = function;
}

DumpFlushRegistration::DumpFlushRegistration( int assetType, DumpFlushFunction function )
{
	GroupDumpers().emplace_back( assetType, function );
}

bool DB_HasDumper( int assetType )
{
	return Dumpers()[assetType] != nullptr;
}

ZoneDumpContext::ZoneDumpContext( const LoadedZone &zone, OutputFolder &out, const DumpOptions &options )
	: m_zone( zone )
	, m_out( out )
	, m_options( options )
	, m_log( zone )
	, m_materialCopies( zone )
	, m_index( zone )
	, m_effectOrder( zone, m_index, [&out]( std::string_view material ) { return TechniqueSetInFile( out, material ); } )
	, m_list( zone, m_index, m_effectOrder, out )
	, m_loadScreen( FindLoadScreenPictures( zone ) )
{
	for ( size_t i = 0; i < zone.allAssets.size(); ++i )
	{
		const ZoneAsset &asset = zone.allAssets[i];
		if ( !IsStub( asset ) )
			m_assetsOfType[asset.type].push_back( asset.header.data );
		if ( asset.topLevel )
			m_listPlaces[asset.type].emplace( asset.header.data, static_cast< int >( i ) );
	}
	for ( const LoadScreenPicture &screen : m_loadScreen )
	{
		m_loadScreenMaterials.push_back( *zone.allAssets[screen.asset].header.material );
		m_loadScreenMaterials.back().info.name = screen.material.c_str();
	}
}

const char *ZoneDumpContext::ZoneName() const
{
	return m_zone.zoneName.c_str();
}

bool ZoneDumpContext::WriteText( std::string_view path, std::string_view text )
{
	return m_out.WriteText( "raw/" + std::string( path ), text );
}

bool ZoneDumpContext::WriteData( std::string_view path, const void *data, size_t size )
{
	return m_out.Write( "raw/" + std::string( path ), data, size );
}

bool ZoneDumpContext::UpdateData( std::string_view path, const std::function< std::string( std::string_view present ) > &update )
{
	return m_out.Update( "raw/" + std::string( path ), update );
}

bool ZoneDumpContext::WritePlaceholder( std::string_view path, const void *data, size_t size )
{
	return !m_options.placeholders || m_out.WriteIfMissing( "raw/" + std::string( path ), data, size );
}

bool ZoneDumpContext::AddArchiveFile( std::string_view path, const void *placeholder, size_t size )
{
	m_archiveFiles.emplace( path );
	return m_log.IsMissingFile( path ) || WritePlaceholder( path, placeholder, size );
}

const char *ZoneDumpContext::ScriptString( unsigned int index ) const
{
	return m_zone.GetScriptString( index );
}

int ZoneDumpContext::ScriptStringCount() const
{
	return m_zone.assetList->stringList.count;
}

void ZoneDumpContext::Loss( std::string_view field, std::string_view reason )
{
	m_losses.push_back( LossRecord{ m_curType, m_curName, std::string( field ), std::string( reason ) } );
}

void ZoneDumpContext::AddZoneCsv( std::string_view type, std::string_view arg )
{
	m_wantsDefaultLine = false;
	m_list.AddLine( type, arg );
}

void ZoneDumpContext::AddZoneCsvAt( int place, std::string_view type, std::string_view arg )
{
	m_wantsDefaultLine = false;
	m_list.AddLineAt( place, type, arg );
}

int ZoneDumpContext::AssetPlace() const
{
	return m_curAsset;
}

void ZoneDumpContext::SuppressDefaultCsv()
{
	m_wantsDefaultLine = false;
}

const void *ZoneDumpContext::FindAsset( int assetType, std::string_view name ) const
{
	const int asset = m_index.Find( assetType, name );
	return asset < 0 ? nullptr : m_zone.allAssets[asset].header.data;
}

const void *ZoneDumpContext::FindFirstAsset( int assetType ) const
{
	return AssetAt( assetType, 0 );
}

size_t ZoneDumpContext::AssetCount( int assetType ) const
{
	return m_assetsOfType[assetType].size();
}

const void *ZoneDumpContext::AssetAt( int assetType, size_t index ) const
{
	return index < m_assetsOfType[assetType].size() ? m_assetsOfType[assetType][index] : nullptr;
}

std::vector< std::string_view > ZoneDumpContext::ForeignAssets( int assetType ) const
{
	std::vector< std::string_view > names;
	for ( const ZoneAsset &asset : m_zone.allAssets )
	{
		if ( asset.type == assetType && IsStub( asset ) )
			names.push_back( WithoutStubMark( DB_GetXAssetHeaderName( asset.type, &asset.header ) ) );
	}
	return names;
}

std::string ZoneDumpContext::ReadRawFile( std::string_view path ) const
{
	return m_out.ReadRawFile( path );
}

int ZoneDumpContext::ListPlace( int assetType, const void *asset ) const
{
	const auto place = m_listPlaces[assetType].find( asset );
	return place == m_listPlaces[assetType].end() ? -1 : place->second;
}

bool ZoneDumpContext::IsMpZone() const
{
	return m_zone.isMultiplayer;
}

std::string_view ZoneDumpContext::NameInMaterialFile( const Material &material ) const
{
	return m_materialCopies.NameInFile( material );
}

bool ZoneDumpContext::HadNoPhysicsPreset( const XModel &model ) const
{
	return m_log.HadNoPhysicsPreset( model.name );
}

bool ZoneDumpContext::HadNoPhysicsPreset( const DynEntityDef &entity ) const
{
	return m_log.HadNoPhysicsPreset( entity.pose.origin );
}

std::vector< std::string > ZoneDumpContext::UnknownColorCorrections() const
{
	return m_options.exact ? m_log.UnknownColorCorrections() : std::vector< std::string >();
}

std::string ZoneDumpContext::WeaponFolder( const WeaponDef &weapon ) const
{
	return ::WeaponFolder( m_zone, weapon );
}

std::vector< EffectElement > ZoneDumpContext::EffectElements() const
{
	return m_effectOrder.Elements( m_curAsset );
}

void ZoneDumpContext::DumpAsset( int asset, DumpStats &stats )
{
	const ZoneAsset &entry = m_zone.allAssets[asset];
	if ( IsStub( entry ) || !m_options.types[entry.type] || asset == m_zone.errorLog )
		return;

	m_curAsset = asset;
	m_curType = g_assetNames[entry.type];
	m_curName = DB_GetXAssetHeaderName( entry.type, &entry.header );
	m_wantsDefaultLine = true;
	m_list.BeginAsset( asset );

	const void *data = entry.header.data;
	for ( size_t i = 0; i < m_loadScreen.size(); ++i )
	{
		if ( m_loadScreen[i].asset == asset )
		{
			data = &m_loadScreenMaterials[i];
			m_wantsDefaultLine = false;
		}
	}

	const DumpFunction dump = Dumpers()[entry.type];
	if ( dump && ( !dump( data, *this ) || !WriteCharacterList( entry ) ) )
	{
		std::fprintf( stderr, "ERROR: cannot dump %s '%s'\n", m_curType.c_str(), m_curName.c_str() );
		++stats.assetsFailed;
	}
	else if ( dump )
	{
		++stats.assetsDumped;
	}
	if ( m_wantsDefaultLine )
		m_list.AddDefaultLine();
}

void ZoneDumpContext::DumpGroups( DumpStats &stats )
{
	for ( const auto &[type, dump] : GroupDumpers() )
	{
		if ( !m_options.types[type] )
			continue;
		m_curType = g_assetNames[type];
		m_curName = m_zone.zoneName;
		m_list.BeginGroup( type );
		if ( !dump( *this ) )
		{
			std::fprintf( stderr, "ERROR: cannot dump the %s assets\n", m_curType.c_str() );
			++stats.assetsFailed;
		}
	}
}

bool ZoneDumpContext::WriteCharacterList( const ZoneAsset &asset )
{
	CharacterList list;
	if ( !ReadCharacterList( asset, list ) )
		return true;
#ifdef GAME_COD4
	const char *lineEnd = "\r\n";
#else
	const char *lineEnd = "\n";
#endif
	std::string text;
	for ( const AssetName &line : list.assets )
		text += std::string( g_assetNames[line.type] ) + "," + line.name + lineEnd;
	return WriteData( std::string( g_assetNames[list.listedAs.type] ) + "/" + list.listedAs.name + ".csv", text.data(), text.size() );
}

bool ZoneDumpContext::WriteLoadScreen()
{
	if ( m_loadScreen.empty() || !m_options.allTypes )
		return true;
	const std::string path = "maps/" + ( EndsWithNoCase( m_zone.zoneName, "_load" ) ? m_zone.zoneName.substr( 0, m_zone.zoneName.size() - 5 ) : m_zone.zoneName ) + ".csv";
	std::string text;
	for ( const LoadScreenPicture &screen : m_loadScreen )
	{
		text += screen.key + "," + screen.material + "\n";
		m_curType = "ui_map";
		m_curName = path;
		Loss( screen.key, "the name of this material is not in the fastfile, '" + screen.material + "' was written" );
	}
	m_list.AddLineAt( m_loadScreen.front().asset, "ui_map", path );
	return WriteText( path, text );
}

// Lines of the zone source that only made an error. The new fastfile needs them to have the same errors, but when there is a file for the asset
// by now, the line would do more than before
bool ZoneDumpContext::IsFailedLineNeeded( const AssetName &asset ) const
{
	const std::string file = RawFileOfLine( asset );
	return m_options.exact && !file.empty() && m_out.FindRawFile( file ).empty();
}

void ZoneDumpContext::AddFailedLines( int place, std::string_view missingFile )
{
	for ( const auto &[asset, nextMissingFile] : m_log.FailedAssets() )
	{
		const std::string line = AssetLine( asset.type, asset.name );
		if ( nextMissingFile == AssetKey( missingFile ) && IsFailedLineNeeded( asset ) && m_failedLinesWithPlace.insert( line ).second )
			m_list.AddLineAt( place, g_assetNames[asset.type], asset.name );
	}
}

// the ones that did not get a place
std::vector< std::string > ZoneDumpContext::FailedLines() const
{
	std::vector< std::string > lines;
	std::vector< std::string > comments;
	for ( const auto &[asset, nextMissingFile] : m_log.FailedAssets() )
	{
		const std::string line = AssetLine( asset.type, asset.name );
		if ( !IsFailedLineNeeded( asset ) )
			comments.push_back( "// " + line );
		else if ( !m_failedLinesWithPlace.contains( line ) )
			lines.push_back( line );
	}
	if ( !comments.empty() )
		lines.push_back( "// not found when the fastfile was made:" );
	lines.insert( lines.end(), comments.begin(), comments.end() );
	return lines;
}

bool ZoneDumpContext::WriteReports() const
{
	const std::string stem = "loss_report/" + m_zone.zoneName;
	if ( !m_archiveFiles.empty() && !m_out.WriteText( stem + "_iwd_files.txt", JoinLines( { m_archiveFiles.begin(), m_archiveFiles.end() } ) ) )
		return false;
	if ( !m_log.Text().empty() && !m_out.WriteText( stem + "_linker_errors.txt", m_log.Text() ) )
		return false;
	std::string text = "asset_type,asset_name,field,reason\n";
	for ( const LossRecord &loss : m_losses )
		text += CsvField( loss.assetType ) + "," + CsvField( loss.assetName ) + "," + CsvField( loss.field ) + "," + CsvField( loss.reason ) + "\n";
	return m_out.WriteText( stem + ".csv", text );
}

bool ZoneDumpContext::Run( DumpStats &outStats )
{
	outStats = DumpStats{};
	for ( size_t i = 0; i < m_zone.allAssets.size(); ++i )
		DumpAsset( static_cast< int >( i ), outStats );
	DumpGroups( outStats );
	const auto listedPieces = std::count_if( m_zone.unsavedAssets.begin(), m_zone.unsavedAssets.end(),
		[]( const UnsavedAsset &asset ) { return asset.type == ASSET_TYPE_XMODELPIECES; } );
	if ( static_cast< size_t >( listedPieces ) > m_assetsOfType[ASSET_TYPE_XMODELPIECES].size() )
	{
		m_curType = g_assetNames[ASSET_TYPE_XMODELPIECES];
		m_curName.clear();
		Loss( "name", "the linker saves nothing but an invalid pointer for an xmodelpieces line of a zone list, so the line and its file are missing" );
	}
	if ( m_list.MissesEarlyAssets() )
	{
		m_curType = "zone";
		m_curName = m_zone.zoneName;
		Loss( "ignore", "some assets of other fastfiles were loaded before the ignore lines; their lines are only written when these fastfiles were unlinked into the same folder before" );
	}
	const bool ok = WriteLoadScreen() && ( !m_options.allTypes || ( m_list.Write( m_out, FailedLines(), m_ignoreLists ) && WriteReports() ) );
	outStats.losses = m_losses.size();
	return ok && outStats.assetsFailed == 0;
}

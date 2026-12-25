/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "linker_log.h"
#include "text.h"

#include <algorithm>
#include <cstdio>

namespace
{
	// what a message has between two other parts, empty when it is a different message
	std::string_view Between( std::string_view message, std::string_view before, std::string_view after )
	{
		const size_t start = message.find( before );
		if ( start == std::string_view::npos )
			return {};
		message.remove_prefix( start + before.size() );
		const size_t end = message.find( after );
		return end == std::string_view::npos ? std::string_view() : message.substr( 0, end );
	}
}

LinkerLog::LinkerLog( const LoadedZone &zone )
{
	if ( zone.errorLog < 0 )
		return;
	m_text = TextOfRawFile( *zone.allAssets[zone.errorLog].header.rawfile );
	ForEachLine( m_text, [&]( std::string_view message )
	{
		if ( const std::string_view path = Between( message, "Sound file '", "' not found" ); !path.empty() )
		{
			m_missingFiles.insert( AssetKey( path ) );
			for ( FailedAsset &failed : m_failedAssets )
			{
				if ( failed.nextMissingFile.empty() )
					failed.nextMissingFile = AssetKey( path );
			}
		}
		if ( const std::string_view model = Between( message, "no physics preset specified for the FX model [", "]" ); !model.empty() )
			m_modelsWithoutPhysics.insert( AssetKey( model ) );
		if ( const std::string_view place = Between( message, "no physics preset specified for the DynEntity at [", "]" ); !place.empty() )
			m_entitiesWithoutPhysics.emplace( place );
		if ( const std::string_view name = Between( message, "failed to find color correction entry '", "'" ); !name.empty() )
			m_unknownColorCorrections.emplace_back( name );
		if ( const std::string_view name = Between( message, "Unable to load \"localizedstrings/", ".str\"" ); !name.empty() )
			AddFailedAsset( "localize", name );

		// the lists of characters have lines with assets, too
		const std::string_view source = Between( message, "found in source file '", "'" );
		if ( source.empty() || source.find( "zone_source/" ) != std::string_view::npos )
			AddFailedAsset( Between( message, "' of type '", "'" ), Between( message, "failed loading '", "' of type '" ) );
	} );
}

void LinkerLog::AddFailedAsset( std::string_view type, std::string_view name )
{
	const int assetType = DB_FindAssetTypeByName( std::string( type ).c_str() );
	const auto isSame = [&]( const FailedAsset &failed ) { return failed.asset.type == assetType && failed.asset.name == name; };
	if ( assetType >= 0 && !name.empty() && std::none_of( m_failedAssets.begin(), m_failedAssets.end(), isSame ) )
		m_failedAssets.push_back( { { static_cast< XAssetType >( assetType ), std::string( name ) }, {} } );
}

bool LinkerLog::IsMissingFile( std::string_view path ) const
{
	return m_missingFiles.contains( AssetKey( path ) );
}

bool LinkerLog::HadNoPhysicsPreset( std::string_view model ) const
{
	return m_modelsWithoutPhysics.contains( AssetKey( model ) );
}

bool LinkerLog::HadNoPhysicsPreset( const float origin[3] ) const
{
	char place[160];
	std::snprintf( place, sizeof( place ), "%.1f,%.1f,%.1f", origin[0], origin[1], origin[2] );
	return m_entitiesWithoutPhysics.contains( std::string_view( place ) );
}

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "zone_compare.h"
#include "asset_index.h"
#include "moved_entries.h"
#include "struct_compare.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <map>
#include <queue>
#include <tuple>

namespace
{
	struct ComparedZones
	{
		const LoadedZone &a;
		const LoadedZone &b;
		const CompareOptions &options;
		CompareReport &report;
	};

	void Add( const ComparedZones &zones, CompareDifferences &differences, const std::string &path, const std::string &a, const std::string &b, const char *note = "" )
	{
		differences.Add( { path, a, b, note }, zones.options.maxSamples );
	}

	void CompareSizes( const ComparedZones &zones )
	{
		CompareDifferences &layout = zones.report.layout;
		const auto compare = [&]( const std::string &name, uint32_t a, uint32_t b )
		{
			if ( a != b )
				Add( zones, layout, name, std::to_string( a ), std::to_string( b ) );
		};
		compare( "size of the fastfile", zones.a.header.size, zones.b.header.size );
		compare( "size of the streamed data", zones.a.header.externalSize, zones.b.header.externalSize );
		for ( int block = 0; block < MAX_XFILE_COUNT; ++block )
			compare( std::string( "size of the block \"" ) + DB_GetBlockName( block ) + '"', zones.a.header.blockSize[block], zones.b.header.blockSize[block] );
		compare( "number of the streamed data", zones.a.runtimeArrays, zones.b.runtimeArrays );
	}

	// Compares the order of two lists of names. An entry that only one of them has does not count as a move of all entries behind it.
	void CompareLists( const ComparedZones &zones, const char *title, const std::vector< std::string > &a, const std::vector< std::string > &b )
	{
		const auto report = [&]( const std::string &name, const std::string &placeA, const std::string &placeB )
		{
			Add( zones, zones.report.order, "place of " + name + " in the " + title, placeA, placeB );
		};
		std::map< std::string, std::queue< uint32_t > > placesInB;
		for ( size_t i = 0; i < b.size(); ++i )
			placesInB[b[i]].push( static_cast< uint32_t >( i ) );

		std::vector< size_t > entries;
		std::vector< uint32_t > places;
		for ( size_t i = 0; i < a.size(); ++i )
		{
			std::queue< uint32_t > &left = placesInB[a[i]];
			if ( left.empty() )
			{
				report( a[i], std::to_string( i ), "none" );
				continue;
			}
			entries.push_back( i );
			places.push_back( left.front() );
			left.pop();
		}
		for ( auto &[name, left] : placesInB )
		{
			for ( ; !left.empty(); left.pop() )
				report( name, "none", std::to_string( left.front() ) );
		}

		for ( const size_t moved : FindMovedEntries( places ) )
			report( a[entries[moved]], std::to_string( entries[moved] ), std::to_string( places[moved] ) );
	}

	std::vector< std::string > AssetNames( const XAssetList &list )
	{
		std::vector< std::string > names;
		for ( int i = 0; i < list.assetCount; ++i )
			names.push_back( std::string( g_assetNames[list.assets[i].type] ) + ' ' + DB_GetXAssetName( &list.assets[i] ) );
		return names;
	}

	std::vector< std::string > ScriptStrings( const LoadedZone &zone )
	{
		std::vector< std::string > strings;
		for ( int i = 0; i < zone.assetList->stringList.count; ++i )
			strings.push_back( '"' + std::string( zone.GetScriptString( i ) ) + '"' );
		return strings;
	}

	// type, name, and a number for several assets with the same name
	using AssetKey = std::tuple< XAssetType, std::string, int >;
	using AssetIndex = std::map< AssetKey, const ZoneAsset * >;

	AssetIndex IndexAssets( const LoadedZone &zone, const std::array< bool, ASSET_TYPE_COUNT > &types )
	{
		AssetIndex index;
		for ( const ZoneAsset &asset : zone.allAssets )
		{
			if ( !types[asset.type] )
				continue;
			AssetKey key = { asset.type, DB_GetXAssetHeaderName( asset.type, &asset.header ), 0 };
			while ( !index.try_emplace( key, &asset ).second )
				++std::get< int >( key );
		}
		return index;
	}

	std::string AssetText( const AssetKey &key )
	{
		return std::string( g_assetNames[std::get< XAssetType >( key )] ) + ' ' + std::get< std::string >( key );
	}

	void AddResult( CompareReport &report, AssetComparison &&asset )
	{
		AssetCounts &counts = report.types[asset.type];
		if ( asset.different.count > 0 )
		{
			++counts.different;
			++report.total.different;
			report.different.push_back( std::move( asset ) );
		}
		else if ( asset.undefined.count > 0 )
		{
			++counts.undefined;
			++report.total.undefined;
			report.undefined.push_back( std::move( asset ) );
		}
		else
		{
			++counts.identical;
			++report.total.identical;
		}
	}

	void CompareAssets( const ComparedZones &zones, const std::array< bool, ASSET_TYPE_COUNT > &types )
	{
		const AssetIndex indexA = IndexAssets( zones.a, types );
		const AssetIndex indexB = IndexAssets( zones.b, types );
		CompareReport &report = zones.report;

		StructComparison comparison( zones.a, zones.b, zones.options, report );
		for ( const auto &[key, assetA] : indexA )
		{
			const XAssetType type = std::get< XAssetType >( key );
			const auto other = indexB.find( key );
			if ( other == indexB.end() )
			{
				++report.types[type].missing;
				++report.total.missing;
				report.missing.push_back( AssetText( key ) );
				continue;
			}
			AddResult( report, comparison.CompareAsset( type, std::get< std::string >( key ), assetA->header, other->second->header ) );
		}
		for ( const auto &[key, assetB] : indexB )
		{
			if ( indexA.contains( key ) )
				continue;
			++report.types[std::get< XAssetType >( key )].extra;
			++report.total.extra;
			report.extra.push_back( AssetText( key ) );
		}
		if ( !zones.options.onlySomeTypes )
			comparison.CompareDataOrder();
	}

	// Entries of the asset list whose asset is not in the fastfile: linker_pc writes only the address that it had in its own memory.
	void CompareUnsavedAssets( const ComparedZones &zones, XAssetType type )
	{
		std::vector< UnsavedAsset > unsaved[2];
		for ( const LoadedZone *zone : { &zones.a, &zones.b } )
		{
			for ( const UnsavedAsset &asset : zone->unsavedAssets )
			{
				if ( asset.type == type )
					unsaved[zone == &zones.b].push_back( asset );
			}
		}
		const auto &[a, b] = unsaved;
		if ( a.empty() && b.empty() )
			return;

		AssetComparison result = { type, "<address in the asset list>" };
		if ( a.size() != b.size() )
			Add( zones, result.different, "number", std::to_string( a.size() ), std::to_string( b.size() ) );
		for ( size_t i = 0; i < std::min( a.size(), b.size() ); ++i )
		{
			if ( a[i].address != b[i].address )
				Add( zones, result.undefined, "asset list[" + std::to_string( a[i].index ) + ']', FormatUnsigned( a[i].address ), FormatUnsigned( b[i].address ),
					"address in the memory of the linker" );
		}
		if ( result.different.count + result.undefined.count > 0 )
			AddResult( zones.report, std::move( result ) );
	}

	// Files without a difference so far must have the same bytes, too: once without the values that the linker leaves undefined and, when these
	// are the same, over everything.
	void CompareHashes( const ComparedZones &zones )
	{
		if ( !zones.report.IsIdentical( false ) )
			return;
		const auto compare = [&]( uint64_t a, uint64_t b )
		{
			if ( a == b )
				return;
			char textA[32];
			char textB[32];
			std::snprintf( textA, sizeof( textA ), "%016" PRIX64, a );
			std::snprintf( textB, sizeof( textB ), "%016" PRIX64, b );
			Add( zones, zones.report.layout, "hash of the contents", textA, textB, "there is a difference that the comparison does not know" );
		};
		compare( zones.a.hashOfDefinedBytes, zones.b.hashOfDefinedBytes );
		if ( zones.report.IsIdentical( true ) )
			compare( zones.a.hash, zones.b.hash );
	}
}

CompareReport CompareZones( const LoadedZone &a, const LoadedZone &b, const std::array< bool, ASSET_TYPE_COUNT > &types, const CompareOptions &options )
{
	CompareReport report;
	const ComparedZones zones = { a, b, options, report };
	if ( !options.onlySomeTypes )
	{
		CompareSizes( zones );
		CompareLists( zones, "asset list", AssetNames( *a.assetList ), AssetNames( *b.assetList ) );
		CompareLists( zones, "script string list", ScriptStrings( a ), ScriptStrings( b ) );
	}
	CompareAssets( zones, types );
	for ( int type = 0; type < ASSET_TYPE_COUNT; ++type )
	{
		if ( types[type] )
			CompareUnsavedAssets( zones, static_cast< XAssetType >( type ) );
	}
	if ( !options.onlySomeTypes )
		CompareHashes( zones );
	return report;
}

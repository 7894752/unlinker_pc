/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump_context.h"
#include "loaded_zone.h"
#include "output_folder.h"
#include "text.h"
#include "zone_compare.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cwchar>
#include <exception>
#include <filesystem>
#include <new>
#include <string>
#include <string_view>
#include <vector>

namespace
{
	struct Options
	{
		std::vector< std::filesystem::path > files;
		std::filesystem::path outFolder;
		bool list = false;
		bool stats = false;
		bool noDump = false;
		bool overwrite = false;
		bool compare = false;
		bool help = false;
		DumpOptions dump;
		CompareOptions comparison;
	};

	void PrintUsage()
	{
		std::printf(
			"Writes the contents of a fastfile of %s back into the raw files that linker_pc reads.\n"
			"\n"
			"  unlinker_%s <file.ff> [options]\n"
			"      --out <folder>      output folder, <zone name> in the current folder when it is not given\n"
			"      --overwrite         replace files that are already there with other content\n"
			"      --assets a,b        only these asset types, without a zone list\n"
			"      --placeholders      also write empty files for streamed images and sounds that a fastfile does not contain\n"
			"      --exact             restore also what only makes the new fastfile the same: the order of equal models in a World at War map (this\n"
			"                          needs two entities for most models), and lines of the zone source that did not work\n"
			"      --list              print the asset list\n"
			"      --stats             print sizes and the number of assets\n"
			"      --no-dump           write nothing\n"
			"\n"
			"  unlinker_%s --compare <a.ff> <b.ff> [options]\n"
			"      --assets a,b        only these asset types\n"
			"      --max-diffs <n>     differences printed for each asset\n"
			"      --all-diffs         print all differences\n"
			"      --strict            count differences in values that the linker leaves undefined\n",
			DB_GAME_TITLE, DB_GAME_NAME, DB_GAME_NAME );
	}

	// "1 file", "2 files"
	std::string Counted( size_t number, const char *one, const char *several )
	{
		return std::to_string( number ) + ' ' + ( number == 1 ? one : several );
	}

	bool ParseAssetTypes( std::string_view text, std::array< bool, ASSET_TYPE_COUNT > &outTypes, std::string &outError )
	{
		outTypes.fill( false );
		for ( size_t pos = 0; pos <= text.size(); )
		{
			const size_t end = std::min( text.find( ',', pos ), text.size() );
			const std::string name( text.substr( pos, end - pos ) );
			const int type = DB_FindAssetTypeByName( name.c_str() );
			if ( type < 0 )
			{
				outError = "unknown asset type '" + name + "'";
				return false;
			}
			outTypes[type] = true;
			pos = end + 1;
		}
		return true;
	}

	bool ParseCommandLine( const std::vector< std::wstring > &args, Options &out, std::string &outError )
	{
		out.dump.types.fill( true );
		for ( size_t i = 0; i < args.size(); ++i )
		{
			const std::string arg = NarrowText( args[i] );
			const bool takesValue = arg == "--out" || arg == "--assets" || arg == "--max-diffs";
			if ( takesValue && i + 1 == args.size() )
			{
				outError = arg + " needs a value";
				return false;
			}
			const std::wstring &value = takesValue ? args[++i] : args[i];

			if ( arg == "--out" )
				out.outFolder = value;
			else if ( arg == "--assets" )
			{
				out.dump.allTypes = false;
				if ( !ParseAssetTypes( NarrowText( value ), out.dump.types, outError ) )
					return false;
			}
			else if ( arg == "--max-diffs" )
			{
				wchar_t *end = nullptr;
				const long count = std::wcstol( value.c_str(), &end, 10 );
				if ( value.empty() || *end || count < 0 )
				{
					outError = "--max-diffs needs a number, not '" + NarrowText( value ) + "'";
					return false;
				}
				out.comparison.maxSamples = static_cast< size_t >( count );
			}
			else if ( arg == "--all-diffs" )
				out.comparison.maxSamples = SIZE_MAX;
			else if ( arg == "--strict" )
				out.comparison.strict = true;
			else if ( arg == "--compare" )
				out.compare = true;
			else if ( arg == "--list" )
				out.list = true;
			else if ( arg == "--stats" )
				out.stats = true;
			else if ( arg == "--no-dump" )
				out.noDump = true;
			else if ( arg == "--overwrite" )
				out.overwrite = true;
			else if ( arg == "--placeholders" )
				out.dump.placeholders = true;
			else if ( arg == "--exact" )
				out.dump.exact = true;
			else if ( arg == "--help" || arg == "-h" )
				out.help = true;
			else if ( arg.starts_with( "-" ) )
			{
				outError = "unknown option '" + arg + "'";
				return false;
			}
			else
				out.files.push_back( args[i] );
		}

		const size_t filesNeeded = out.compare ? 2 : 1;
		if ( !out.help && out.files.size() != filesNeeded )
		{
			outError = out.compare ? "--compare needs two fastfiles" : "one fastfile expected";
			return false;
		}
		return true;
	}

	bool LoadZone( const std::filesystem::path &path, LoadedZone &outZone, bool forComparison = false )
	{
		try
		{
			DB_LoadFastFile( path, outZone, forComparison );
			return true;
		}
		catch ( const DB_LoadError &error )
		{
			std::fprintf( stderr, "ERROR: %s: %s\n", NarrowText( path.native() ).c_str(), error.what() );
			return false;
		}
	}

	void PrintAssetList( const LoadedZone &zone, const std::array< bool, ASSET_TYPE_COUNT > &types )
	{
		for ( int i = 0; i < zone.assetList->assetCount; ++i )
		{
			const XAsset &asset = zone.assetList->assets[i];
			if ( types[asset.type] )
				std::printf( "%d\t%s\t%s\n", i, g_assetNames[asset.type], DB_GetXAssetName( &asset ) );
		}
	}

	void PrintStats( const LoadedZone &zone )
	{
		std::printf( "%s (%s, version %u)\n", zone.zoneName.c_str(), DB_GAME_TITLE, zone.version );
		std::printf( "  %llu bytes, unpacked %u, external %u\n", zone.fileSize, zone.header.size, zone.header.externalSize );
		for ( int i = 0; i < MAX_XFILE_COUNT; ++i )
			std::printf( "  block %d %-17s %10u bytes\n", i, DB_GetBlockName( i ), zone.header.blockSize[i] );
		std::printf( "  %d script strings\n\n", zone.assetList->stringList.count );

		struct Count
		{
			int listed = 0;
			int used = 0;
			int external = 0;
		};
		std::array< Count, ASSET_TYPE_COUNT > counts = {};
		Count total;
		for ( const ZoneAsset &asset : zone.allAssets )
		{
			int Count::*kind = IsStub( asset ) ? &Count::external : asset.topLevel ? &Count::listed : &Count::used;
			++( counts[asset.type].*kind );
			++( total.*kind );
		}
		std::printf( "  %-18s %8s %8s %8s\n", "assets", "listed", "inside", "external" );
		for ( int type = 0; type < ASSET_TYPE_COUNT; ++type )
		{
			const Count &count = counts[type];
			if ( count.listed + count.used + count.external > 0 )
				std::printf( "  %-18s %8d %8d %8d%s\n", g_assetNames[type], count.listed, count.used, count.external, DB_HasDumper( type ) ? "" : "  not supported" );
		}
		std::printf( "  %-18s %8d %8d %8d\n", "total", total.listed, total.used, total.external );
	}

	void PrintFiles( const char *title, const std::vector< std::string > &files )
	{
		constexpr size_t MAX_PRINTED = 20;
		if ( files.empty() )
			return;
		std::printf( "%s %s:\n", Counted( files.size(), "file", "files" ).c_str(), title );
		for ( size_t i = 0; i < std::min( files.size(), MAX_PRINTED ); ++i )
			std::printf( "  %s\n", files[i].c_str() );
		if ( files.size() > MAX_PRINTED )
			std::printf( "  and %zu more\n", files.size() - MAX_PRINTED );
	}

	int Dump( const LoadedZone &zone, const Options &options )
	{
		OutputFolder out( options.outFolder.empty() ? options.files[0].stem() : options.outFolder, options.overwrite );
		if ( !out.Create() )
			return 1;
		ZoneDumpContext context( zone, out, options.dump );
		DumpStats stats;
		const bool ok = context.Run( stats );

		const char *zoneName = zone.zoneName.c_str();
		std::printf( "%s: %s, %s written (%.1f MB), %zu unchanged\n", zoneName, Counted( stats.assetsDumped, "asset", "assets" ).c_str(),
			Counted( out.FilesWritten(), "file", "files" ).c_str(), static_cast< double >( out.BytesWritten() ) / ( 1024.0 * 1024.0 ), out.FilesUnchanged() );
		if ( stats.losses > 0 && options.dump.allTypes )
			std::printf( "%s that the fastfile does not have: loss_report/%s.csv\n", Counted( stats.losses, "detail", "details" ).c_str(), zoneName );
		else if ( stats.losses > 0 )
			std::printf( "%s that the fastfile does not have, a run without --assets lists them\n", Counted( stats.losses, "detail", "details" ).c_str() );
		if ( context.ArchiveFiles() > 0 && options.dump.allTypes )
			std::printf( "%s only in the .iwd files of the game: loss_report/%s_iwd_files.txt\n", Counted( context.ArchiveFiles(), "file", "files" ).c_str(), zoneName );
		PrintFiles( "kept, there with other content already (--overwrite replaces them)", out.FilesKept() );
		PrintFiles( "that two assets of this fastfile fill differently, the first one was written", out.FilesClashing() );
		if ( !context.Ignored().missingZones.empty() )
		{
			std::printf( "%s of other fastfiles. The ignore list is only complete when these are unlinked into the same folder first:",
				Counted( context.Ignored().foreignAssets, "asset", "assets" ).c_str() );
			for ( const std::string &base : context.Ignored().missingZones )
				std::printf( " %s", base.c_str() );
			std::printf( "\n" );
		}
		return ok ? 0 : 1;
	}

	int Compare( const Options &options )
	{
		LoadedZone a;
		LoadedZone b;
		if ( !LoadZone( options.files[0], a, true ) || !LoadZone( options.files[1], b, true ) )
			return 1;
		CompareOptions comparison = options.comparison;
		comparison.onlySomeTypes = !options.dump.allTypes;
		const CompareReport report = CompareZones( a, b, options.dump.types, comparison );
		PrintCompareReport( a, b, report, comparison );
		return report.IsIdentical( comparison.strict ) ? 0 : 1;
	}

	int Run( const std::vector< std::wstring > &args )
	{
		Options options;
		std::string error;
		if ( !ParseCommandLine( args, options, error ) )
		{
			std::fprintf( stderr, "ERROR: %s (--help lists the options)\n", error.c_str() );
			return 1;
		}
		if ( options.help )
		{
			PrintUsage();
			return 0;
		}
		if ( options.compare )
			return Compare( options );

		LoadedZone zone;
		if ( !LoadZone( options.files[0], zone ) )
			return 1;
		if ( options.list )
			PrintAssetList( zone, options.dump.types );
		if ( options.stats )
			PrintStats( zone );
		if ( options.noDump || ( options.outFolder.empty() && ( options.list || options.stats ) ) )
			return 0;
		return Dump( zone, options );
	}
}

int wmain( int argc, wchar_t **argv )
{
	try
	{
		return Run( std::vector< std::wstring >( argv + 1, argv + argc ) );
	}
	catch ( const std::bad_alloc & )
	{
		std::fprintf( stderr, "ERROR: out of memory\n" );
	}
	catch ( const std::exception &e )
	{
		std::fprintf( stderr, "ERROR: %s\n", e.what() );
	}
	return 1;
}

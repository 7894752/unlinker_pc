/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "compare_report.h"
#include "text.h"

#include <cstdio>

namespace
{
	void PrintZone( char letter, const LoadedZone &zone )
	{
		std::printf( "  %c: %s (%u bytes, %d script strings, %zu assets)\n", letter, NarrowText( zone.filePath.native() ).c_str(), zone.header.size,
			zone.assetList->stringList.count, zone.allAssets.size() );
	}

	void PrintCounts( const char *name, const AssetCounts &counts )
	{
		std::printf( "%-18s %9d %9d %9d %9d %9d\n", name, counts.identical, counts.undefined, counts.different, counts.missing, counts.extra );
	}

	void PrintLine()
	{
		std::printf( "%-18s %9s %9s %9s %9s %9s\n", "------------------", "---------", "---------", "---------", "---------", "---------" );
	}

	void PrintSamples( const CompareDifferences &differences, const char *indent )
	{
		for ( const CompareDifference &sample : differences.samples )
		{
			const std::string note = sample.note.empty() ? "" : "  [" + sample.note + ']';
			std::printf( "%s%s: %s vs %s%s\n", indent, sample.path.c_str(), sample.a.c_str(), sample.b.c_str(), note.c_str() );
		}
		if ( differences.count > differences.samples.size() )
		{
			std::printf( "%s... (%zu more, --all-diffs or --max-diffs <number> prints them)\n", indent,
				differences.count - differences.samples.size() );
		}
	}

	void PrintFileDifferences( const char *title, const char *tag, const CompareDifferences &differences )
	{
		if ( differences.count == 0 )
			return;
		std::printf( "\n%s (%u):\n", title, differences.count );
		PrintSamples( differences, ( std::string( "  [" ) + tag + "] " ).c_str() );
	}

	void PrintNames( const char *title, char sign, const std::vector< std::string > &names )
	{
		if ( names.empty() )
			return;
		std::printf( "\n%s (%zu):\n", title, names.size() );
		for ( const std::string &name : names )
			std::printf( "  %c %s\n", sign, name.c_str() );
	}
}

bool CompareReport::IsIdentical( bool strict ) const
{
	return total.different == 0 && total.missing == 0 && total.extra == 0 && ( total.undefined == 0 || !strict )
		&& order.count == 0 && padding.count == 0 && sharing.count == 0 && layout.count == 0;
}

void PrintCompareReport( const LoadedZone &a, const LoadedZone &b, const CompareReport &report, const CompareOptions &options )
{
	std::printf( "Compare (%s):\n", DB_GAME_TITLE );
	PrintZone( 'A', a );
	PrintZone( 'B', b );

	std::printf( "\n%-18s %9s %9s %9s %9s %9s\n", "Asset Type", "Identical", "Undefined", "Different", "Missing", "Extra" );
	PrintLine();
	for ( int type = 0; type < ASSET_TYPE_COUNT; ++type )
	{
		const AssetCounts &counts = report.types[type];
		if ( counts.identical + counts.undefined + counts.different + counts.missing + counts.extra > 0 )
			PrintCounts( g_assetNames[type], counts );
	}
	PrintLine();
	PrintCounts( "TOTAL", report.total );

	PrintFileDifferences( "Padding Differences", "padding", report.padding );
	PrintFileDifferences( "Sharing Differences", "sharing", report.sharing );
	PrintFileDifferences( "Order Differences", "order", report.order );
	PrintFileDifferences( "Layout Differences", "layout", report.layout );
	PrintNames( "Missing in B", '-', report.missing );
	PrintNames( "Extra in B", '+', report.extra );

	if ( !report.undefined.empty() )
	{
		std::printf( "\nOnly Undefined Values Differ (%zu assets):\n", report.undefined.size() );
		for ( const AssetComparison &asset : report.undefined )
		{
			std::printf( "  [undefined] %s %s (%u)\n", g_assetNames[asset.type], asset.name.c_str(), asset.undefined.count );
			PrintSamples( asset.undefined, "    " );
		}
	}
	if ( !report.different.empty() )
	{
		std::printf( "\nDifferences (%zu assets):\n", report.different.size() );
		for ( const AssetComparison &asset : report.different )
		{
			std::printf( "  [diff] %s %s (%u)\n", g_assetNames[asset.type], asset.name.c_str(), asset.different.count );
			PrintSamples( asset.different, "    " );
			PrintSamples( asset.undefined, "    [undefined] " );
		}
	}

	const AssetCounts &total = report.total;
	const char *result = "DIFFERENT";
	if ( report.IsIdentical( true ) )
		result = "IDENTICAL";
	else if ( report.IsIdentical( false ) )
		result = options.strict ? "IDENTICAL EXCEPT UNDEFINED VALUES, not allowed by --strict" : "IDENTICAL EXCEPT UNDEFINED VALUES";
	else if ( total.different == 0 && total.missing == 0 && total.extra == 0 )
		result = "SAME ASSETS IN ANOTHER ORDER OR LAYOUT";
	std::printf( "\nResult: %s (%d identical, %d undefined, %d different, %d missing, %d extra; %u order, %u padding, %u sharing, %u layout)\n",
		result, total.identical, total.undefined, total.different, total.missing, total.extra,
		report.order.count, report.padding.count, report.sharing.count, report.layout.count );
}

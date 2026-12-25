/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COMPARE_REPORT_H
#define COMPARE_REPORT_H

#include "loaded_zone.h"

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct CompareOptions
{
	size_t maxSamples = 20;		// how many differences of every kind are printed, for each asset
	bool strict = false;		// undefined values count as well
	bool onlySomeTypes = false;	// some asset types are compared instead of the whole file
};

struct CompareDifference
{
	std::string path;
	std::string a;
	std::string b;
	std::string note;
};

struct CompareDifferences
{
	uint32_t count = 0;
	std::vector< CompareDifference > samples;	// the first ones

	void Add( CompareDifference difference, size_t maxSamples )
	{
		++count;
		if ( samples.size() < maxSamples )
			samples.push_back( std::move( difference ) );
	}
};

struct AssetComparison
{
	XAssetType type;
	std::string name;
	CompareDifferences different;
	CompareDifferences undefined;	// values that the linker never sets
};

struct AssetCounts
{
	int identical = 0;
	int undefined = 0;		// identical apart from undefined values
	int different = 0;
	int missing = 0;
	int extra = 0;
};

struct CompareReport
{
	std::array< AssetCounts, ASSET_TYPE_COUNT > types = {};
	AssetCounts total;

	std::vector< AssetComparison > undefined;
	std::vector< AssetComparison > different;
	std::vector< std::string > missing;
	std::vector< std::string > extra;

	CompareDifferences order;		// of assets, script strings and shared data
	CompareDifferences padding;		// bytes between the members of a structure
	CompareDifferences sharing;		// two pointers have the same target in only one of the files
	CompareDifferences layout;		// sizes and blocks

	bool IsIdentical( bool strict ) const;
};

void PrintCompareReport( const LoadedZone &a, const LoadedZone &b, const CompareReport &report, const CompareOptions &options );

#endif

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ZONE_LIST_H
#define ZONE_LIST_H

#include "ignore_list.h"
#include "list_roles.h"
#include "output_folder.h"
#include "tree_traces.h"

#include <string>
#include <string_view>
#include <vector>

inline const std::string ASSET_LIST_FOLDER = "zone_source/english/assetlist/";

std::string AssetLine( int assetType, std::string_view name );

// raw file that the linker loads for a line of the zone source, empty for a type without a file of its own
std::string RawFileOfLine( const AssetName &line );
std::string JoinLines( const std::vector< std::string > &lines );

// technique set that the raw file of a material names, empty when the output folder does not have the file
std::string TechniqueSetInFile( const OutputFolder &out, std::string_view material );

/*
The lists that linker_pc needs to build the fastfile again:

	zone_source/<zone>.csv						one line for every asset that does not come along with another one
	zone_source/<zone>_include.csv				a part of these lines that came from another file, see tree_traces.h
	zone_source/english/assetlist/<zone>.csv	all assets of this zone, for the "ignore" lines of other zones
*/
class ZoneList
{
public:
	ZoneList( const LoadedZone &zone, const AssetIndex &index, EffectOrder &effectOrder, const OutputFolder &out );

	// the lines that follow belong to this entry of LoadedZone::allAssets
	void BeginAsset( int asset );
	// the lines that follow stand for all assets of this type and go to the place of the first one
	void BeginGroup( int assetType );

	void AddLine( std::string_view type, std::string_view arg );
	void AddDefaultLine();
	// puts a line at the place of an asset that has no line of its own
	void AddLineAt( int asset, std::string_view type, std::string_view arg );

	// lastLines go to the end of the zone source
	bool Write( OutputFolder &out, const std::vector< std::string > &lastLines, IgnoreLists &outIgnoreLists ) const;

	// true when assets of other fastfiles would need a line, but their raw files are not in the output folder
	bool MissesEarlyAssets() const;

private:
	bool IsMadeByLinker( const ZoneAsset &asset ) const;
	std::vector< std::string > AssetList() const;

	const LoadedZone &m_zone;
	const AssetIndex &m_index;
	std::vector< int > m_earlyAssets;	// assets of other fastfiles that were loaded before the "ignore" lines were read
	std::vector< ListRole > m_roles;	// of each entry of LoadedZone::allAssets
	AssetRange m_included;
	std::vector< std::vector< std::string > > m_lines;
	int m_place = -1;
};

#endif

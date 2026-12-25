/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef EFFECT_ORDER_H
#define EFFECT_ORDER_H

#include "dump.h"
#include "asset_index.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/*
linker_pc sorts the elements of an effect: first the looping ones, then the others. But it registers everything that they use in the order
of the file, and this order is still visible in the asset list of the fastfile. So the list tells how the two kinds were mixed, at least
where the elements brought something new along.
*/
class EffectOrder
{
public:
	// technique set of a material that belongs to another fastfile, empty when it is not known
	using ForeignTechniqueSet = std::function< std::string( std::string_view material ) >;

	EffectOrder( const LoadedZone &zone, const AssetIndex &index, ForeignTechniqueSet foreignTechniqueSet );

	// Finds the order for all effects in a piece of the asset list that was loaded because of its last entry, the root. Returns the begin
	// of the piece: later than first when the root is an effect that cannot have brought along the entries before
	int Resolve( int first, int root );

	// true for an effect that nothing in the fastfile loads, although an effect between it and the root can have done that
	bool IsHidden( int effect, int root );

	// the looping and one-shot elements of an effect (an entry of LoadedZone::allAssets) in the order of its file
	std::vector< EffectElement > Elements( int effect ) const;

private:
	class Search;

	// an effect and the end of the asset list when the linker began to load it
	using Load = std::pair< int, int >;

	struct Step
	{
		int elem = 0;
		int end = 0;				// the end of the asset list after the element was loaded
		int hiddenImpact = -1;		// place of the effect on impact in the asset list, when the fastfile does not name it
		int emission = -1;			// place of the emitted effect
		std::vector< Load > loads;	// the effects that came along
	};

	// the entries of the asset list that are there when an asset is loaded
	struct Brought
	{
		std::set< int > entries;
		bool anyTechniqueSet = false;	// it uses materials of other fastfiles

		bool IsPossible( int entry, XAssetType type ) const { return entries.contains( entry ) || ( anyTechniqueSet && type == ASSET_TYPE_TECHNIQUE_SET ); }
	};

	bool IsEffect( int entry ) const;
	bool HasLoader( int effect, const std::vector< int > &users );
	bool IsLoadedBy( int effect, int user );
	int BeginOf( int effect, int first );
	const std::vector< Step > *FindOrder( const Load &load );
	void Accept( const Load &load );
	int ListPlace( XAssetType type, std::string_view name ) const;
	std::vector< AssetName > UsesOf( int asset ) const;
	const Brought &BroughtBy( XAssetType type, std::string_view name );

	const LoadedZone &m_zone;
	const AssetIndex &m_index;
	ForeignTechniqueSet m_foreignTechniqueSet;
	int m_listed = 0;	// length of the asset list
	std::array< std::unordered_map< std::string, int >, ASSET_TYPE_COUNT > m_listPlace;	// with the assets of other fastfiles
	std::vector< bool > m_isHidden;	// effects in the asset list that were loaded without a trace of the asset that did it
	std::map< std::pair< XAssetType, std::string >, Brought > m_brought;
	std::map< Load, std::optional< std::vector< Step > > > m_found;
	int m_depth = 0;	// of effects that use effects
	std::unordered_map< int, std::vector< Step > > m_orders;
};

#endif

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_ORDER_H
#define MATERIAL_ORDER_H

#include "layered_material.h"

#include <compare>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

/*
The linker sorts all materials that are loaded by then and numbers them (GfxDrawSurfFields::materialSortedIndex). The materials that only
serve as layers of others are sorted too, but they do not get into the fastfile. So an unused number between two materials says that there
was another one, with a sort key between those of the two.
*/
class MaterialOrder
{
public:
	explicit MaterialOrder( const std::vector< const Material * > &materials );

	// Finds an unused number for every layer and gives it the sort key that leads there.
	void FindSortKeys( std::list< LayerMaterial > &layers ) const;

private:
	// what the linker compares, in this order
	struct SortValues
	{
		bool isUnlit;
		uint8_t sortKey;
		bool hasNoLightmap;
		unsigned int prepass;	// see GfxDrawSurfFields::prepass
		bool writesNoDepth;
		std::string litShader;
		std::string techSet;
		std::string name;

		auto operator<=>( const SortValues & ) const = default;
	};

	static bool IsBefore( const SortValues &a, const SortValues &b );
	static bool ReadValues( const Material &material, SortValues &values );
	static SortValues ValuesOfLayer( const LayerMaterial &layer, uint8_t sortKey );
	std::vector< unsigned int > UnusedNumbersFor( const SortValues &values ) const;
	bool IsBetweenLightmaps( unsigned int number ) const;

	std::map< unsigned int, SortValues > m_materials;	// by their numbers
	std::set< unsigned int > m_unusedNumbers;
};

#endif

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_order.h"
#include "binary_util.h"
#include "material_format.h"
#include "technique_name.h"
#include "core/text.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <tuple>

namespace
{
	// real maps have less than 100
	constexpr size_t MAX_LAYERS = 500;

	/*
	Costs of the pair layer and number. Numbers that belong to a layer in any case are filled first, then every layer gets one, if possible
	with a usual sort key. In doubt the layer that lies higher in the layered materials has the higher sort key.
	*/
	constexpr int COST_IMPOSSIBLE = 40'000'000;
	constexpr int COST_NO_NUMBER = 10'000'000;
	constexpr int COST_NUMBER_OF_LAYER = -10'000'000;
	constexpr int COST_LESS_USUAL = 10'000;

	/*
	Gives every row a column of its own so that the sum of the costs is the lowest one (Hungarian algorithm). There must be at least as many
	columns as rows. In the arrays, rows and columns count from 1; column 0 stands for the row that is looking for its place.
	*/
	std::vector< size_t > CheapestColumns( const std::vector< std::vector< int > > &costs )
	{
		const size_t columnCount = costs.empty() ? 0 : costs[0].size();
		std::vector< int64_t > rowPotential( costs.size() + 1 );
		std::vector< int64_t > columnPotential( columnCount + 1 );
		std::vector< size_t > rowOfColumn( columnCount + 1 );
		for ( size_t row = 1; row <= costs.size(); ++row )
		{
			std::vector< int64_t > slack( columnCount + 1, std::numeric_limits< int64_t >::max() );
			std::vector< size_t > previousColumn( columnCount + 1 );
			std::vector< bool > isVisited( columnCount + 1 );
			rowOfColumn[0] = row;
			size_t column = 0;
			while ( rowOfColumn[column] )
			{
				isVisited[column] = true;
				const size_t movedRow = rowOfColumn[column];
				size_t nextColumn = 0;
				for ( size_t i = 1; i <= columnCount; ++i )
				{
					if ( isVisited[i] )
						continue;
					const int64_t reducedCost = costs[movedRow - 1][i - 1] - rowPotential[movedRow] - columnPotential[i];
					if ( reducedCost < slack[i] )
					{
						slack[i] = reducedCost;
						previousColumn[i] = column;
					}
					if ( !nextColumn || slack[i] < slack[nextColumn] )
						nextColumn = i;
				}
				const int64_t change = slack[nextColumn];
				for ( size_t i = 0; i <= columnCount; ++i )
				{
					if ( isVisited[i] )
					{
						rowPotential[rowOfColumn[i]] += change;
						columnPotential[i] -= change;
					}
					else
						slack[i] -= change;
				}
				column = nextColumn;
			}
			for ( ; column; column = previousColumn[column] )
				rowOfColumn[column] = rowOfColumn[previousColumn[column]];
		}

		std::vector< size_t > columnOfRow( costs.size() );
		for ( size_t column = 1; column <= columnCount; ++column )
		{
			if ( rowOfColumn[column] )
				columnOfRow[rowOfColumn[column] - 1] = column - 1;
		}
		return columnOfRow;
	}
}

MaterialOrder::MaterialOrder( const std::vector< const Material * > &materials )
{
	unsigned int end = 0;
	std::set< unsigned int > usedNumbers;
	for ( const Material *material : materials )
	{
		// a material that was loaded after the sorting has no values in drawSurf
		if ( !material->info.drawSurf.packed )
			continue;
		const unsigned int number = static_cast< unsigned int >( material->info.drawSurf.fields.materialSortedIndex );
		usedNumbers.insert( number );
		end = std::max( end, number + 1 );
		SortValues values;
		if ( ReadValues( *material, values ) )
			m_materials.emplace( number, values );
	}
	for ( unsigned int number = 0; number < end; ++number )
	{
		if ( !usedNumbers.count( number ) )
			m_unusedNumbers.insert( number );
	}
}

// Returns false when the technique set is in another fastfile and its name does not tell enough.
bool MaterialOrder::ReadValues( const Material &material, SortValues &values )
{
	const MaterialTechniqueSet *techSet = material.techniqueSet;
	if ( !techSet || !techSet->name )
		return false;
	values.techSet = WithoutStubMark( techSet->name );
	values.name = WithoutStubMark( material.info.name );
	values.isUnlit = false;
	if ( techSet->name[0] == ',' )
	{
		values.litShader = UsualLitShader( values.techSet );
		if ( values.litShader.empty() )
			return false;
	}
	else if ( const MaterialTechnique *technique = techSet->techniques[TECHNIQUE_LIT] )
	{
		if ( !technique->passCount || !technique->passArray[0].pixelShader )
			return false;
		values.litShader = WithoutStubMark( technique->passArray[0].pixelShader->name );
	}
	else
		values.isUnlit = true;
	values.sortKey = material.info.sortKey;
	values.hasNoLightmap = !( material.info.gameFlags & MTL_GAMEFLAG_LIGHTMAP );
	values.prepass = static_cast< unsigned int >( material.info.drawSurf.fields.prepass );
	values.writesNoDepth = !( material.stateFlags & MTL_STATE_FLAG_WRITES_DEPTH );
	return true;
}

MaterialOrder::SortValues MaterialOrder::ValuesOfLayer( const LayerMaterial &layer, uint8_t sortKey )
{
	const Material &material = layer.Get();
	SortValues values;
	values.isUnlit = false;
	values.sortKey = sortKey;
	values.hasNoLightmap = !( material.info.gameFlags & MTL_GAMEFLAG_LIGHTMAP );
	values.techSet = WithoutStubMark( material.techniqueSet->name );
	values.litShader = UsualLitShader( values.techSet );
	values.name = material.info.name;

	const std::vector< std::string_view > layers = TextureLayers( values.techSet );
	const char kind = layers.empty() ? 'm' : layers[0][0];
	values.writesNoDepth = kind != 'r' && kind != 't';
	// 0: the technique "zprepass", which only opaque materials without a suffix have, 1: another one for the depth, 3: none
	const bool hasSuffix = !layers.empty() && !values.techSet.ends_with( layers[0] );
	values.prepass = values.writesNoDepth ? 3 : kind == 'r' && !hasSuffix ? 0 : 1;
	return values;
}

bool MaterialOrder::IsBefore( const SortValues &a, const SortValues &b )
{
	const auto startOf = []( const SortValues &values ) {
		return std::tie( values.isUnlit, values.sortKey, values.hasNoLightmap, values.prepass, values.writesNoDepth, values.litShader );
	};
	// Materials that write depth and have the same shader are sorted by its constants before their names count
	if ( startOf( a ) == startOf( b ) && !a.writesNoDepth )
		return false;
	return a < b;
}

std::vector< unsigned int > MaterialOrder::UnusedNumbersFor( const SortValues &values ) const
{
	unsigned int first = 0;
	unsigned int end = m_materials.empty() ? 0 : m_materials.rbegin()->first;
	for ( const auto &[number, other] : m_materials )
	{
		if ( IsBefore( other, values ) )
			first = std::max( first, number + 1 );
		else if ( IsBefore( values, other ) )
			end = std::min( end, number );
	}
	if ( first >= end )
		return {};
	return { m_unusedNumbers.lower_bound( first ), m_unusedNumbers.lower_bound( end ) };
}

// Materials of other fastfiles are sorted as well and have unused numbers, but they are hardly ever made for the world. So a number between
// two materials with a lightmap belongs to a layer.
bool MaterialOrder::IsBetweenLightmaps( unsigned int number ) const
{
	const auto next = m_materials.upper_bound( number );
	return next != m_materials.end() && next != m_materials.begin() && !next->second.hasNoLightmap && !std::prev( next )->second.hasNoLightmap;
}

void MaterialOrder::FindSortKeys( std::list< LayerMaterial > &layers ) const
{
	if ( layers.size() > MAX_LAYERS )
		return;

	// a column for every unused number, then one for every layer that finds none
	const std::vector< unsigned int > numbers( m_unusedNumbers.begin(), m_unusedNumbers.end() );
	std::vector< std::vector< int > > costs;
	std::vector< std::vector< uint8_t > > sortKeys;
	for ( const LayerMaterial &layer : layers )
	{
		std::vector< int > &costOfColumn = costs.emplace_back( numbers.size(), COST_IMPOSSIBLE );
		std::vector< uint8_t > &sortKeyOfColumn = sortKeys.emplace_back( numbers.size() );
		int costOfSortKey = 0;
		for ( uint8_t sortKey : layer.PossibleSortKeys() )
		{
			for ( unsigned int number : UnusedNumbersFor( ValuesOfLayer( layer, sortKey ) ) )
			{
				const size_t column = std::lower_bound( numbers.begin(), numbers.end(), number ) - numbers.begin();
				if ( costOfColumn[column] != COST_IMPOSSIBLE )
					continue;
				costOfColumn[column] = costOfSortKey - static_cast< int >( layer.Height() * sortKey ) + ( IsBetweenLightmaps( number ) ? COST_NUMBER_OF_LAYER : 0 );
				sortKeyOfColumn[column] = sortKey;
			}
			costOfSortKey += COST_LESS_USUAL;
		}
		costOfColumn.insert( costOfColumn.end(), layers.size(), COST_NO_NUMBER );
	}

	const std::vector< size_t > columns = CheapestColumns( costs );
	size_t row = 0;
	for ( LayerMaterial &layer : layers )
	{
		const bool hasNumber = columns[row] < numbers.size() && costs[row][columns[row]] != COST_IMPOSSIBLE;
		layer.SetSortKey( hasNumber ? sortKeys[row][columns[row]] : layer.PossibleSortKeys().front() );
		++row;
	}
}

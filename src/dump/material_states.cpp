/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_states.h"
#include "material_format.h"

#include <algorithm>

namespace
{
	// more different render states than a material can have in a file of the linker
	constexpr size_t MAX_RENDER_STATES = 64;
}

int MaterialStates::NumberOfPass( std::string_view technique, unsigned int pass )
{
	const std::string name = std::string( technique ) + ( pass ? "_pass" + std::to_string( pass + 1 ) : "" );
	const auto [entry, isNew] = m_passNumbers.emplace( name, static_cast< int >( m_passes.size() ) );
	if ( isNew )
		m_passes.push_back( { StockStateMapOfPass( technique, pass ), name } );
	return entry->second;
}

int MaterialStates::NumberOfUnknownPass( std::string_view techSet, bool forModel, int techniqueType )
{
	const StateMap *map = StockStateMapOfType( techSet, forModel, techniqueType );
	// one number for each state map; no technique has a "," in its name
	const auto [entry, isNew] = m_passNumbers.emplace( "," + map->name, static_cast< int >( m_passes.size() ) );
	if ( isNew )
		m_passes.push_back( { map, "" } );
	return entry->second;
}

int MaterialStates::AddMaterial( const std::vector< RenderState > &renderStates, bool forModel, bool isDecal )
{
	MaterialState material = { {}, forModel, isDecal, { {}, forModel }, false };
	for ( const RenderState &state : renderStates )
	{
		if ( std::find( material.renderStates.begin(), material.renderStates.end(), state ) == material.renderStates.end() && material.renderStates.size() < MAX_RENDER_STATES )
			material.renderStates.push_back( state );
	}
	m_materials.push_back( material );
	return static_cast< int >( m_materials.size() - 1 );
}

bool MaterialStates::SolveMaterial( MaterialState &material, const std::vector< RenderState > &renderStates ) const
{
	std::vector< StateConstraint > constraints;
	for ( const RenderState &state : renderStates )
	{
		const StateConstraint constraint = { m_passes[state.pass].map, state.bits };
		if ( std::find( constraints.begin(), constraints.end(), constraint ) == constraints.end() )
			constraints.push_back( constraint );
	}
	return SolveReferenceState( constraints, material.forModel, material.isDecal, material.reference );
}

// Uses as many render states as fit together, those of trusted passes first, and returns the others.
std::vector< MaterialStates::RenderState > MaterialStates::SolveWithoutDoubtful( MaterialState &material, const std::vector< bool > &isTrusted ) const
{
	std::vector< RenderState > ordered = material.renderStates;
	std::stable_partition( ordered.begin(), ordered.end(), [&]( const RenderState &state ) { return isTrusted[state.pass]; } );

	std::vector< RenderState > fitting, doubtful;
	for ( const RenderState &state : ordered )
	{
		fitting.push_back( state );
		if ( !SolveMaterial( material, fitting ) )
		{
			doubtful.push_back( state );
			fitting.pop_back();
		}
	}
	if ( fitting.empty() && !doubtful.empty() )
		material.reference = { doubtful[0].bits, material.forModel };
	else
		SolveMaterial( material, fitting );
	return doubtful;
}

// The reference and render states that the materials give to the passes whose state map does not explain all of them
std::map< int, std::vector< StateSample > > MaterialStates::SamplesOfDoubtfulPasses()
{
	std::vector< bool > isTrusted( m_passes.size(), false );
	for ( const MaterialState &material : m_materials )
	{
		for ( const RenderState &state : material.renderStates )
		{
			if ( material.isSolved )
				isTrusted[state.pass] = true;
		}
	}

	std::map< int, std::vector< StateSample > > samplesOfPass;
	for ( MaterialState &material : m_materials )
	{
		if ( material.isSolved )
			continue;
		for ( const RenderState &state : SolveWithoutDoubtful( material, isTrusted ) )
		{
			if ( !m_passes[state.pass].name.empty() )
				samplesOfPass[state.pass] = {};
		}
	}
	for ( const MaterialState &material : m_materials )
	{
		for ( const RenderState &state : material.renderStates )
		{
			const auto samples = samplesOfPass.find( state.pass );
			if ( samples == samplesOfPass.end() )
				continue;
			StateBits result = state.bits;
			// what the state map gave before the linker took the smallest polygon offset away
			const bool hadOffset = ( material.reference.bits[1] & GFXS1_POLYGON_OFFSET_MASK ) == GFXS1_POLYGON_OFFSET_1;
			if ( hadOffset && !material.reference.forModel && !( result[1] & GFXS1_POLYGON_OFFSET_MASK ) )
				result[1] |= GFXS1_POLYGON_OFFSET_1;
			const auto known = std::find_if( samples->second.begin(), samples->second.end(),
				[&]( const StateSample &sample ) { return sample.reference == material.reference.bits && sample.result == result; } );
			if ( known != samples->second.end() )
				++known->materialCount;
			else
				samples->second.push_back( { material.reference.bits, result, 1 } );
		}
	}
	return samplesOfPass;
}

void MaterialStates::FindStateMap( Pass &pass, const std::vector< StateSample > &samples )
{
	const auto explainedMaterials = [&]( const StateMap *map ) {
		size_t count = 0;
		for ( const StateSample &sample : samples )
		{
			if ( !map || ApplyStateMap( *map, sample.reference, true ) == sample.result )
				count += sample.materialCount;
		}
		return count;
	};
	const StateMap *best = pass.map;
	for ( const StateMap &map : StockStateMaps() )
	{
		if ( explainedMaterials( &map ) > explainedMaterials( best ) )
			best = &map;
	}
	// Not all reference states need to fit, some can be wrong because of the old state map of this pass
	if ( best != pass.map && explainedMaterials( best ) * 10 >= explainedMaterials( nullptr ) * 9 )
	{
		pass.map = best;
		return;
	}
	auto map = std::make_unique< StateMap >();
	if ( MakeStateMap( pass.name, samples, *map ) )
	{
		pass.map = map.get();
		m_newStateMaps.push_back( std::move( map ) );
	}
}

// Returns false when nothing is left to improve
bool MaterialStates::FindOtherStateMaps()
{
	const std::map< int, std::vector< StateSample > > samplesOfPass = SamplesOfDoubtfulPasses();
	for ( const auto &[pass, samples] : samplesOfPass )
		FindStateMap( m_passes[pass], samples );

	for ( MaterialState &material : m_materials )
	{
		const auto isDoubtful = [&]( const RenderState &state ) { return samplesOfPass.count( state.pass ) != 0; };
		if ( std::any_of( material.renderStates.begin(), material.renderStates.end(), isDoubtful ) )
			material.isSolved = SolveMaterial( material, material.renderStates );
	}
	return !samplesOfPass.empty();
}

void MaterialStates::Solve()
{
	for ( MaterialState &material : m_materials )
		material.isSolved = SolveMaterial( material, material.renderStates );

	// A better state map leads to better reference states, and these to other state maps
	for ( int round = 0; round < 3 && FindOtherStateMaps(); ++round )
	{
	}
}

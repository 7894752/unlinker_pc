/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "state_solver.h"
#include "material_format.h"

#include <algorithm>

namespace
{
	// what the asset converter writes, the usual values first
	const std::vector< uint32_t > ALPHA_TESTS = { GFXS0_ATEST_DISABLE, GFXS0_ATEST_GE_128, GFXS0_ATEST_GT_0, GFXS0_ATEST_LT_128 };
	const std::vector< uint32_t > CULL_FACES = { GFXS0_CULL_BACK, GFXS0_CULL_NONE, GFXS0_CULL_FRONT };
	const std::vector< uint32_t > DEPTH_TESTS = {
		GFXS1_DEPTHTEST_LESSEQUAL, GFXS1_DEPTHTEST_DISABLE, GFXS1_DEPTHTEST_EQUAL, GFXS1_DEPTHTEST_ALWAYS, GFXS1_DEPTHTEST_LESS,
	};
	const std::vector< uint32_t > POLYGON_OFFSETS = { 0, GFXS1_POLYGON_OFFSET_1, GFXS1_POLYGON_OFFSET_2, GFXS1_POLYGON_OFFSET_SHADOWMAP };
	const std::vector< uint32_t > POLYGON_OFFSETS_OF_DECALS = { GFXS1_POLYGON_OFFSET_1, 0, GFXS1_POLYGON_OFFSET_2, GFXS1_POLYGON_OFFSET_SHADOWMAP };
	const std::vector< uint32_t > BLENDS = {
		BlendRgb( GFXS_BLENDOP_DISABLE, GFXS_BLEND_ONE, GFXS_BLEND_ZERO ),
		BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_SRCALPHA, GFXS_BLEND_INVSRCALPHA ),
		BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_ONE, GFXS_BLEND_ONE ),
		BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_INVDESTCOLOR, GFXS_BLEND_ONE ),
		BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_SRCALPHA, GFXS_BLEND_ONE ),
		BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_ZERO, GFXS_BLEND_SRCCOLOR ),
		BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_ONE, GFXS_BLEND_INVSRCALPHA ),
	};
	constexpr uint32_t SEPARATE_ALPHA_OFF = GFXS_BLENDOP_DISABLE << 24 | GFXS_BLEND_ZERO << 20 | GFXS_BLEND_ONE << 16;

	// The values of a block that are worth a try: only the one of the results when a state map always copies the block
	std::vector< uint32_t > Choices( const std::vector< StateConstraint > &constraints, StateBlock block, const std::vector< uint32_t > &usual )
	{
		const StateBits mask = StateBlockMask( block );
		const int word = mask[0] ? 0 : 1;
		std::vector< uint32_t > choices = usual;
		for ( const StateConstraint &constraint : constraints )
		{
			const std::vector< StateRule > &rules = constraint.map->rules[block];
			const uint32_t seen = constraint.result[word] & mask[word];
			if ( rules.size() == 1 && rules[0].CopiesReference() )
				return { seen };
			if ( std::find( choices.begin(), choices.end(), seen ) == choices.end() )
				choices.push_back( seen );
		}
		return choices;
	}

	std::vector< uint32_t > BlendChoices( const std::vector< StateConstraint > &constraints )
	{
		// A pass with colors multiplied by their alpha belongs to a material with normal blending
		const uint32_t premultiplied = BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_ONE, GFXS_BLEND_INVSRCALPHA );
		const bool isBlended = std::any_of( constraints.begin(), constraints.end(),
			[&]( const StateConstraint &constraint ) { return ( constraint.result[0] & GFXS0_BLEND_RGB_MASK ) == premultiplied; } );
		std::vector< uint32_t > usual = BLENDS;
		if ( isBlended )
			std::swap( usual[0], usual[1] );
		return Choices( constraints, STATE_BLEND, usual );
	}

	std::vector< uint32_t > DepthTestChoices( const std::vector< StateConstraint > &constraints, const std::vector< uint32_t > &cullFaces )
	{
		// The converter turns the depth test of 2D materials off together with the culling
		const bool isUntested = std::all_of( constraints.begin(), constraints.end(),
			[]( const StateConstraint &constraint ) { return constraint.result[1] & GFXS1_DEPTHTEST_DISABLE; } );
		std::vector< uint32_t > usual = DEPTH_TESTS;
		if ( isUntested && cullFaces.size() == 1 && cullFaces[0] == GFXS0_CULL_NONE )
			std::swap( usual[0], usual[1] );
		return Choices( constraints, STATE_DEPTH_TEST, usual );
	}

	// Adds the blocks that no condition tests: from a pass that copies them, otherwise the usual values
	StateBits CompleteReference( const std::vector< StateConstraint > &constraints, StateBits reference )
	{
		reference[0] |= SEPARATE_ALPHA_OFF | GFXS0_COLORWRITE_RGB;
		if ( !( reference[0] & GFXS0_BLENDOP_RGB_MASK ) )
			reference[1] |= GFXS1_DEPTHWRITE;

		for ( StateBlock block : { STATE_BLEND_ALPHA, STATE_DEPTH_WRITE, STATE_COLOR_WRITE, STATE_STENCIL, STATE_WIREFRAME } )
		{
			const auto copying = std::find_if( constraints.begin(), constraints.end(),
				[&]( const StateConstraint &constraint ) { return MatchingStateRule( *constraint.map, block, reference ).CopiesReference(); } );
			if ( copying == constraints.end() )
				continue;
			const StateBits mask = StateBlockMask( block );
			for ( int word = 0; word < 2; ++word )
				reference[word] = ( reference[word] & ~mask[word] ) | ( copying->result[word] & mask[word] );
		}
		return reference;
	}

	bool Explains( const std::vector< StateConstraint > &constraints, const ReferenceState &reference )
	{
		return std::all_of( constraints.begin(), constraints.end(),
			[&]( const StateConstraint &constraint ) { return ApplyStateMap( *constraint.map, reference.bits, reference.forModel ) == constraint.result; } );
	}
}

bool SolveReferenceState( const std::vector< StateConstraint > &constraints, bool forModel, bool isDecal, ReferenceState &reference )
{
	const std::vector< uint32_t > cullFaces = Choices( constraints, STATE_CULL_FACE, CULL_FACES );
	const std::vector< uint32_t > depthTests = DepthTestChoices( constraints, cullFaces );
	const std::vector< uint32_t > blends = BlendChoices( constraints );
	const std::vector< uint32_t > alphaTests = Choices( constraints, STATE_ALPHA_TEST, ALPHA_TESTS );
	// The linker removes the smallest offset from materials that are not for models, so nothing in the fastfile shows it
	const std::vector< uint32_t > &polygonOffsets = isDecal ? POLYGON_OFFSETS_OF_DECALS : POLYGON_OFFSETS;

	// all combinations, those with more unusual values later
	const size_t count = 2 * alphaTests.size() * blends.size() * polygonOffsets.size() * cullFaces.size() * depthTests.size();
	for ( size_t combination = 0; combination < count; ++combination )
	{
		size_t rest = combination;
		const auto next = [&rest]( const std::vector< uint32_t > &choices ) {
			const uint32_t choice = choices[rest % choices.size()];
			rest /= choices.size();
			return choice;
		};
		StateBits tested = {};
		tested[1] = next( depthTests );
		tested[0] = next( cullFaces );
		tested[1] |= next( polygonOffsets );
		tested[0] |= next( blends );
		tested[0] |= next( alphaTests );
		const ReferenceState candidate = { CompleteReference( constraints, tested ), rest == 0 ? forModel : !forModel };
		if ( Explains( constraints, candidate ) )
		{
			reference = candidate;
			return true;
		}
	}
	return false;
}

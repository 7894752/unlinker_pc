/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef STATE_MAP_H
#define STATE_MAP_H

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using StateBits = std::array< uint32_t, 2 >;

// the blocks of a state map file in their fixed order
enum StateBlock
{
	STATE_ALPHA_TEST,
	STATE_BLEND,
	STATE_BLEND_ALPHA,
	STATE_CULL_FACE,
	STATE_DEPTH_TEST,
	STATE_DEPTH_WRITE,
	STATE_COLOR_WRITE,
	STATE_POLYGON_OFFSET,
	STATE_STENCIL,
	STATE_WIREFRAME,
	STATE_BLOCK_COUNT,
};

struct StateRule
{
	StateBits testMask = {};	// the rule applies when these bits of the reference state are equal to testValue
	StateBits testValue = {};
	StateBits clear = {};		// bits that the value replaces, none for "passthrough"
	StateBits set = {};

	bool Matches( const StateBits &reference ) const;
	bool CopiesReference() const;
};

/*
A material has one reference state; the state map of a pass says how the render state of the pass follows from it. Every block has rules of
the form "condition: condition: value;", the first one that applies counts, and the last value has no condition. The conditions of all state
maps written by this program test only the fields of CONDITION_FIELDS.
*/
struct StateMap
{
	std::string name;
	std::array< std::string, STATE_BLOCK_COUNT > blocks;
	std::array< std::vector< StateRule >, STATE_BLOCK_COUNT > rules;
};

struct NamedStateValue
{
	const char *name;
	uint32_t value;
};

struct StateField
{
	const char *condition;	// name in a condition, null when no condition tests the field
	int word;
	uint32_t mask;
	int shift;
	std::span< const NamedStateValue > values;
};

enum ConditionField
{
	CONDITION_ALPHA_TEST,
	CONDITION_BLEND_OP,
	CONDITION_SRC_BLEND,
	CONDITION_DEST_BLEND,
	CONDITION_CULL_FACE,
	CONDITION_DEPTH_TEST,
	CONDITION_POLYGON_OFFSET,
	CONDITION_FIELD_COUNT,
};
extern const std::array< StateField, CONDITION_FIELD_COUNT > CONDITION_FIELDS;

// bits of the render state that a block writes
StateBits StateBlockMask( StateBlock block );

const StateRule &MatchingStateRule( const StateMap &map, StateBlock block, const StateBits &reference );

// The render state of a pass as the linker computes it. forModel: the material has the tool flag for models, otherwise the linker
// takes away the smallest polygon offset.
StateBits ApplyStateMap( const StateMap &map, const StateBits &reference, bool forModel );

std::string StateMapText( const StateMap &map );

// the state maps that come with the mod tools
const std::vector< StateMap > &StockStateMaps();

// The state map that the original file of a technique names. The names of the techniques follow fixed rules, the state map is not stored.
const StateMap *StockStateMapOfPass( std::string_view technique, unsigned int pass );

// The same for a technique set of which only the name is known. techSet: without the prefix of the vertex format.
const StateMap *StockStateMapOfType( std::string_view techSet, bool forModel, int techniqueType );

struct StateSample
{
	StateBits reference;
	StateBits result;
	size_t materialCount;	// materials that have these states
};

// Makes a state map that turns every reference state into its result; false when two samples contradict each other.
bool MakeStateMap( std::string_view name, std::span< const StateSample > samples, StateMap &map );

#endif

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_ELEMENT_TEXT_H
#define DUMP_FX_ELEMENT_TEXT_H

#include "core/dump.h"

struct FxElemDef;

namespace fx_curve
{

struct ElementGraphs;

}

/*
One element of an effect in the text format of the effects editor.
*/
namespace fx_text
{

constexpr size_t MAX_ELEMENT_NAME = 47;

// What the element does not know itself
struct ElementSettings
{
	std::string name;						// only for the list of the editor and for error messages
	bool isLooping = false;
	std::string_view hiddenImpact;			// see EffectElement
	std::string_view hiddenEmission;
	int priority = 0;						// of the whole effect, World at War only
	bool isLast = false;
};

// what the element shows: its first material, model, effect or sound
std::string VisualName( const FxElemDef &elem );

// false for the unknown types of a damaged file
bool IsTypeKnown( const FxElemDef &elem );

// only for elements of a known type
void AppendElement( const FxElemDef &elem, const fx_curve::ElementGraphs &graphs, const ElementSettings &settings, DumpContext &context, std::string &out );

}

#endif

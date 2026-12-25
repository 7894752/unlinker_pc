/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "core/dump.h"
#include "dump/fx_element_graphs.h"
#include "dump/fx_element_text.h"
#include "dump/text_format.h"

#include <algorithm>
#include <set>
#include <span>

using namespace dump_text;

static constexpr int ENDLESS = 0x7FFFFFFF;

/*
All elements: the looping ones, the one-shot ones and those that the linker copied from emitted effects. Empty when a damaged file has
impossible numbers of them.
*/
static std::span< const FxElemDef > AllElements( const FxEffectDef &effect )
{
	if ( !effect.elemDefs || effect.elemDefCountLooping < 0 || effect.elemDefCountOneShot < 0 || effect.elemDefCountEmission < 0 )
		return {};
	return { effect.elemDefs, static_cast< size_t >( effect.elemDefCountLooping ) + effect.elemDefCountOneShot + effect.elemDefCountEmission };
}

/*
The fastfile does not have the names of the elements. The name of what an element shows tells most; a number behind it keeps the
names apart.
*/
static std::string ChooseName( const FxElemDef &elem, std::set< std::string > &usedNames )
{
	const std::string visual = fx_text::VisualName( elem );
	std::string suffix;
	for ( int number = 2; ; ++number )
	{
		std::string name = visual.substr( 0, fx_text::MAX_ELEMENT_NAME - suffix.size() ) + suffix;
		if ( usedNames.insert( name ).second )
			return name;
		suffix = " " + std::to_string( number );
	}
}

/*
How long the looping elements of an effect go on. The linker calculates it from them.
*/
static int LoopingLife( std::span< const FxElemDef > loopingElements )
{
	long long longest = 0;
	for ( const FxElemDef &elem : loopingElements )
	{
		const FxSpawnDefLooping &looping = elem.spawn.looping;
		if ( looping.count == ENDLESS )
			return ENDLESS;
		longest = std::max( longest, static_cast< long long >( looping.intervalMsec ) * ( looping.count - 1 ) );
	}
	return static_cast< int >( longest );
}

/*
The linker copies the one-shot elements of the emitted effects behind the others. False when some of them belong to an effect that is
not known.
*/
static bool AreEmittedElementsKnown( const FxEffectDef &effect, const std::vector< EffectElement > &elements, const DumpContext &context )
{
	std::set< std::string > emitted;
	int elemCount = 0;
	for ( const EffectElement &element : elements )
	{
		const char *name = effect.elemDefs[element.index].effectEmitted.name;
		const std::string_view emission = name ? WithoutStubMark( name ) : element.hiddenEmission;
		if ( emission.empty() || !emitted.emplace( emission ).second )
			continue;
		const FxEffectDef *def = static_cast< const FxEffectDef * >( context.FindAsset( ASSET_TYPE_FX, emission ) );
		if ( !def )
			return true;	// an effect of another fastfile, nobody can tell how many elements it has
		elemCount += def->elemDefCountOneShot;
	}
	return elemCount == effect.elemDefCountEmission;
}

/*
Compares what the linker calculates for a whole effect with the fastfile.
*/
static void CheckEffect( const FxEffectDef &effect, const std::vector< EffectElement > &elements, DumpContext &context )
{
	constexpr size_t MAX_ELEMENTS = 32;
	const std::span< const FxElemDef > all = AllElements( effect );
	const bool isLit = std::any_of( all.begin(), all.end(), []( const FxElemDef &elem ) { return elem.lightingFrac != 0; } );
	if ( elements.size() > MAX_ELEMENTS )
		context.Loss( "elements", "linker_pc refuses effects with more than 32 elements" );
	if ( effect.flags != ( isLit ? 1 : 0 ) )
		context.Loss( "flags", "the fastfile says that the effect needs light, but none of its elements has a lighting fraction, or the other way round" );
	if ( effect.msecLoopingLife != LoopingLife( all.first( all.empty() ? 0 : effect.elemDefCountLooping ) ) )
		context.Loss( "msecLoopingLife", "the duration of the effect does not belong to its looping elements" );
	if ( !AreEmittedElementsKnown( effect, elements, context ) )
		context.Loss( "emission", "an element emits an effect whose name is not in the fastfile" );
#ifdef GAME_COD5
	if ( elements.empty() && effect.efPriority != 0 )
		context.Loss( "efPriority", "the priority belongs to an element, and the effect has none" );
#endif
}

/*
All elements of the fastfile that can stand in a file. Those from emitted effects are copies.
*/
static std::vector< const FxElemDef * > ListOwnElements( const DumpContext &context )
{
	std::vector< const FxElemDef * > elems;
	for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_FX ); ++i )
	{
		const FxEffectDef &effect = *static_cast< const FxEffectDef * >( context.AssetAt( ASSET_TYPE_FX, i ) );
		const std::span< const FxElemDef > all = AllElements( effect );
		for ( const FxElemDef &elem : all.first( all.size() - ( all.empty() ? 0 : effect.elemDefCountEmission ) ) )
		{
			if ( fx_text::IsTypeKnown( elem ) )
				elems.push_back( &elem );
		}
	}
	return elems;
}

DUMP_ASSET( ASSET_TYPE_FX, FxEffectDef )
{
	static fx_curve::GraphStore graphs( ListOwnElements( context ) );
	const std::span< const FxElemDef > all = AllElements( *asset );
	std::vector< EffectElement > elements = context.EffectElements();
	std::erase_if( elements, [&]( const EffectElement &element ) { return static_cast< size_t >( element.index ) >= all.size(); } );
	CheckEffect( *asset, elements, context );

	std::string out = "iwfx 2\n\n";
	std::set< std::string > usedNames;
	for ( const EffectElement &element : elements )
	{
		const FxElemDef &elem = all[element.index];
		fx_text::ElementSettings settings;
		settings.name = ChooseName( elem, usedNames );
		settings.isLooping = element.index < asset->elemDefCountLooping;
		settings.hiddenImpact = element.hiddenImpact;
		settings.hiddenEmission = element.hiddenEmission;
		settings.isLast = &element == &elements.back();
#ifdef GAME_COD5
		settings.priority = asset->efPriority;
#endif
		if ( fx_text::IsTypeKnown( elem ) )
			fx_text::AppendElement( elem, graphs.Of( elem ), settings, context, out );
		else
			context.Loss( "\"" + settings.name + "\"", "the element is missing, its type is unknown" );
	}
	return context.WriteText( "fx/" + std::string( asset->name ) + ".efx", out );
}

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "state_map.h"
#include "engine.h"
#include "material_format.h"
#include "technique_name.h"

#include <algorithm>

namespace
{
	constexpr NamedStateValue ALPHA_TESTS[] = {
		{ "Always", GFXS0_ATEST_DISABLE }, { "GE128", GFXS0_ATEST_GE_128 }, { "GT0", GFXS0_ATEST_GT_0 }, { "LT128", GFXS0_ATEST_LT_128 },
	};
	constexpr NamedStateValue BLEND_OPS[] = { { "Disable", 0 }, { "Add", 1 }, { "Subtract", 2 }, { "RevSubtract", 3 }, { "Min", 4 }, { "Max", 5 } };
	constexpr NamedStateValue BLEND_FACTORS[] = {
		{ "Zero", 1 }, { "One", 2 }, { "SrcColor", 3 }, { "InvSrcColor", 4 }, { "SrcAlpha", 5 }, { "InvSrcAlpha", 6 }, { "DestAlpha", 7 },
		{ "InvDestAlpha", 8 }, { "DestColor", 9 }, { "InvDestColor", 10 },
	};
	constexpr NamedStateValue CULL_FACES[] = { { "None", GFXS0_CULL_NONE }, { "Back", GFXS0_CULL_BACK }, { "Front", GFXS0_CULL_FRONT } };
	constexpr NamedStateValue DEPTH_TESTS[] = {
		{ "Disable", GFXS1_DEPTHTEST_DISABLE }, { "Less", GFXS1_DEPTHTEST_LESS }, { "LessEqual", GFXS1_DEPTHTEST_LESSEQUAL },
		{ "Equal", GFXS1_DEPTHTEST_EQUAL }, { "Always", GFXS1_DEPTHTEST_ALWAYS },
	};
	constexpr NamedStateValue POLYGON_OFFSETS[] = { { "0", 0 }, { "1", 1 }, { "2", 2 }, { "shadowmap", 3 } };
	constexpr NamedStateValue SWITCH[] = { { "Enable", 1 }, { "Disable", 0 } };
	constexpr NamedStateValue STENCIL_SIDES[] = { { "Disable", 0 }, { "OneSided", 1 }, { "TwoSided", 3 } };
	constexpr NamedStateValue STENCIL_FUNCS[] = {
		{ "Never", 0 }, { "Less", 1 }, { "Equal", 2 }, { "LessEqual", 3 }, { "Greater", 4 }, { "NotEqual", 5 }, { "GreaterEqual", 6 }, { "Always", 7 },
	};
	constexpr NamedStateValue STENCIL_OPS[] = {
		{ "Keep", 0 }, { "Zero", 1 }, { "Replace", 2 }, { "IncrSat", 3 }, { "DecrSat", 4 }, { "Invert", 5 }, { "Incr", 6 }, { "Decr", 7 },
	};
}

const std::array< StateField, CONDITION_FIELD_COUNT > CONDITION_FIELDS = { {
	{ "mtlAlphaTest", 0, GFXS0_ATEST_MASK, 0, ALPHA_TESTS },
	{ "mtlBlendOp", 0, GFXS0_BLENDOP_RGB_MASK, 8, BLEND_OPS },
	{ "mtlSrcBlend", 0, GFXS0_SRCBLEND_RGB_MASK, 0, BLEND_FACTORS },
	{ "mtlDestBlend", 0, GFXS0_DSTBLEND_RGB_MASK, 4, BLEND_FACTORS },
	{ "mtlCullFace", 0, GFXS0_CULL_MASK, 0, CULL_FACES },
	{ "mtlDepthTest", 1, GFXS1_DEPTHTEST_MASK, 0, DEPTH_TESTS },
	{ "mtlPolygonOffset", 1, GFXS1_POLYGON_OFFSET_MASK, 4, POLYGON_OFFSETS },
} };

namespace
{
	struct BlockLayout
	{
		const char *name;
		std::vector< StateField > fields;	// in the order of the values
	};

	const std::array< BlockLayout, STATE_BLOCK_COUNT > &BlockLayouts()
	{
		static const std::array< BlockLayout, STATE_BLOCK_COUNT > layouts = { {
			{ "alphaTest", { CONDITION_FIELDS[CONDITION_ALPHA_TEST] } },
			{ "blendFunc", { CONDITION_FIELDS[CONDITION_BLEND_OP], CONDITION_FIELDS[CONDITION_SRC_BLEND], CONDITION_FIELDS[CONDITION_DEST_BLEND] } },
			{ "separateAlphaBlendFunc", {
				{ nullptr, 0, GFXS0_BLENDOP_ALPHA_MASK, 24, BLEND_OPS },
				{ nullptr, 0, GFXS0_SRCBLEND_ALPHA_MASK, 16, BLEND_FACTORS },
				{ nullptr, 0, GFXS0_DSTBLEND_ALPHA_MASK, 20, BLEND_FACTORS } } },
			{ "cullFace", { CONDITION_FIELDS[CONDITION_CULL_FACE] } },
			{ "depthTest", { CONDITION_FIELDS[CONDITION_DEPTH_TEST] } },
			{ "depthWrite", { { nullptr, 1, GFXS1_DEPTHWRITE, 0, SWITCH } } },
			{ "colorWrite", { { nullptr, 0, GFXS0_COLORWRITE_RGB, 27, SWITCH }, { nullptr, 0, GFXS0_COLORWRITE_ALPHA, 28, SWITCH } } },
			{ "polygonOffset", { CONDITION_FIELDS[CONDITION_POLYGON_OFFSET] } },
			{ "stencil", {
				{ nullptr, 1, GFXS1_STENCIL_MASK, 6, STENCIL_SIDES },
				{ nullptr, 1, 7u << 17, 17, STENCIL_FUNCS },
				{ nullptr, 1, 7u << 8, 8, STENCIL_OPS },
				{ nullptr, 1, 7u << 11, 11, STENCIL_OPS },
				{ nullptr, 1, 7u << 14, 14, STENCIL_OPS },
				{ nullptr, 1, 7u << 29, 29, STENCIL_FUNCS },
				{ nullptr, 1, 7u << 20, 20, STENCIL_OPS },
				{ nullptr, 1, 7u << 23, 23, STENCIL_OPS },
				{ nullptr, 1, 7u << 26, 26, STENCIL_OPS } } },
			{ "wireframe", { { nullptr, 0, GFXS0_POLYMODE_LINE, 31, SWITCH } } },
		} };
		return layouts;
	}

	std::vector< std::string_view > Split( std::string_view text, std::string_view separator )
	{
		std::vector< std::string_view > parts;
		for ( size_t pos = 0; pos <= text.size(); )
		{
			const size_t end = std::min( text.find( separator, pos ), text.size() );
			std::string_view part = text.substr( pos, end - pos );
			while ( part.starts_with( ' ' ) )
				part.remove_prefix( 1 );
			while ( part.ends_with( ' ' ) )
				part.remove_suffix( 1 );
			parts.push_back( part );
			pos = end + separator.size();
		}
		return parts;
	}

	uint32_t ValueBits( const StateField &field, std::string_view name )
	{
		for ( const NamedStateValue &value : field.values )
		{
			if ( name == value.name )
				return value.value << field.shift;
		}
		return 0;
	}

	const char *ValueName( const StateField &field, const StateBits &bits )
	{
		for ( const NamedStateValue &value : field.values )
		{
			if ( ( bits[field.word] & field.mask ) == value.value << field.shift )
				return value.name;
		}
		return field.values[0].name;
	}

	void SetConditions( std::string_view text, StateRule &rule )
	{
		for ( std::string_view test : Split( text, "&&" ) )
		{
			const std::vector< std::string_view > sides = Split( test, "==" );
			for ( const StateField &field : CONDITION_FIELDS )
			{
				if ( sides[0] == field.condition )
				{
					rule.testMask[field.word] |= field.mask;
					rule.testValue[field.word] |= ValueBits( field, sides[1] );
				}
			}
		}
	}

	void SetValues( StateBlock block, std::string_view text, StateRule &rule )
	{
		if ( text == "passthrough" )
			return;
		const std::vector< StateField > &fields = BlockLayouts()[block].fields;
		const std::vector< std::string_view > values = Split( text, "," );
		for ( size_t i = 0; i < fields.size(); ++i )
		{
			rule.clear[fields[i].word] |= fields[i].mask;
			rule.set[fields[i].word] |= ValueBits( fields[i], values[i] );
		}
		// The linker has the masks of the front side in its table for the back side, so the old bits of the back side stay
		rule.clear[1] &= ~GFXS1_STENCIL_BACK_MASK;
	}

	std::vector< StateRule > ParseBlock( StateBlock block, std::string_view text )
	{
		std::vector< StateRule > rules;
		for ( std::string_view part : Split( text, ";" ) )
		{
			const std::vector< std::string_view > conditions = Split( part, ":" );
			StateRule rule;
			SetValues( block, conditions.back(), rule );
			if ( conditions.size() == 1 )
				rules.push_back( rule );
			for ( size_t i = 0; i + 1 < conditions.size(); ++i )
			{
				rules.push_back( rule );
				SetConditions( conditions[i], rules.back() );
			}
		}
		return rules;
	}

	StateMap ParseStateMap( std::string_view name, const std::array< std::string, STATE_BLOCK_COUNT > &blocks )
	{
		StateMap map;
		map.name = name;
		map.blocks = blocks;
		for ( int block = 0; block < STATE_BLOCK_COUNT; ++block )
			map.rules[block] = ParseBlock( static_cast< StateBlock >( block ), blocks[block] );
		return map;
	}

	struct StockStateMap
	{
		const char *name;
		std::string alphaTest = "passthrough";
		std::string blend = "passthrough";
		std::string blendAlpha = "Disable, One, Zero";
		std::string cullFace = "passthrough";
		std::string depthTest = "passthrough";
		std::string depthWrite = "passthrough";
		std::string colorWrite = "Enable, Enable";
		std::string polygonOffset = "passthrough";
		std::string stencil = "passthrough";
		std::string wireframe = "Disable";
	};

	std::vector< StateMap > MakeStockStateMaps()
	{
		const std::string blendedGreater0 =
			"mtlAlphaTest == Always && mtlBlendOp == Add && mtlSrcBlend == SrcAlpha && mtlDestBlend == InvSrcAlpha: "
			"mtlAlphaTest == Always && mtlBlendOp == Add && mtlSrcBlend == SrcAlpha && mtlDestBlend == One: GT0; passthrough";
		const std::string opaque = "Disable, One, Zero";
		const std::string coverage = "mtlBlendOp == Disable: Disable, One, Zero; Add, InvDestAlpha, One";
		const std::string whereOpaque = "mtlBlendOp == Disable: Enable; Disable";
		const std::string equalToOpaque = "mtlDepthTest == LessEqual && mtlDestBlend == Zero: Equal; mtlDepthTest == LessEqual: LessEqual; Equal";
		const std::string offsetColor = "mtlPolygonOffset == 0: Enable, Enable; Enable, Enable";
		const std::string stencilOff = "Disable, Always, Keep, Keep, Keep, Always, Keep, Keep, Keep";
#ifdef GAME_COD5
		const std::string additiveKeepsAlpha =
			"mtlBlendOp == Add && mtlSrcBlend == One && mtlDestBlend == One: Add, Zero, One; "
			"mtlBlendOp == Add && mtlSrcBlend == InvDestColor && mtlDestBlend == One: Add, Zero, One; ";
		const std::string defaultAlpha = "mtlBlendOp == Disable: Disable, One, Zero; " + additiveKeepsAlpha + "Add, InvDestAlpha, One";
		const std::string additiveDepthTest = "passthrough";
		const std::string shadowmapAlphaTest = "GE128";
#else
		const std::string additiveKeepsAlpha;
		const std::string defaultAlpha = coverage;
		const std::string additiveDepthTest = equalToOpaque;
		const std::string shadowmapAlphaTest = "passthrough";
#endif

		const StockStateMap stockMaps[] = {
			{ .name = "additive", .alphaTest = blendedGreater0, .blend = "Add, InvDestAlpha, One", .blendAlpha = additiveKeepsAlpha + opaque, .depthTest = additiveDepthTest,
				.depthWrite = "Disable" },
			{ .name = "additive_stencil", .alphaTest = blendedGreater0, .blend = "Add, InvDestAlpha, One", .depthTest = equalToOpaque, .depthWrite = "Disable",
				.stencil = "OneSided, Equal, Keep, Keep, Keep, Always, Keep, Keep, Keep" },
			{ .name = "build_floatz", .alphaTest = "Always", .blend = opaque },
			{ .name = "build_shadowmap_color", .blend = opaque, .cullFace = "None", .depthWrite = "Enable" },
			{ .name = "build_shadowmap_depth", .alphaTest = shadowmapAlphaTest, .blend = opaque, .cullFace = "None", .depthWrite = "Enable", .colorWrite = "Disable, Disable",
				.polygonOffset = "shadowmap" },
			{ .name = "build_shadowmap_model", .alphaTest = shadowmapAlphaTest, .blend = opaque, .depthWrite = "Enable", .colorWrite = "Disable, Disable",
				.polygonOffset = "shadowmap" },
			{ .name = "clear_alpha_stencil", .alphaTest = "Always", .blend = opaque, .cullFace = "Back", .depthTest = "Disable", .depthWrite = "Disable",
				.colorWrite = "Disable, Enable", .polygonOffset = "0", .stencil = "OneSided, Always, Zero, Zero, Zero, Always, Zero, Zero, Zero" },
			{ .name = "color_only", .alphaTest = "Always", .blend = opaque, .cullFace = "Back", .depthTest = "LessEqual", .depthWrite = "Disable", .polygonOffset = "0" },
			{ .name = "default", .alphaTest = blendedGreater0, .blendAlpha = defaultAlpha, .depthWrite = whereOpaque, .colorWrite = offsetColor },
			{ .name = "default2d", .alphaTest = blendedGreater0, .blendAlpha = defaultAlpha, .depthTest = "Disable", .depthWrite = "Disable", .colorWrite = offsetColor,
				.polygonOffset = "0", .stencil = stencilOff },
			{ .name = "effect_add", .alphaTest = blendedGreater0, .blendAlpha = additiveKeepsAlpha + "passthrough", .depthWrite = whereOpaque },
			{ .name = "multiply_fog", .alphaTest = blendedGreater0, .blend = "Add, One, One", .depthWrite = whereOpaque,
				.colorWrite = "mtlBlendOp == Disable: Enable, Enable; Enable, Enable" },
			{ .name = "nocolor", .alphaTest = blendedGreater0, .blend = opaque, .depthWrite = whereOpaque, .colorWrite = "Disable, Disable" },
			{ .name = "objective", .blend = "Add, SrcAlpha, One", .cullFace = "Back", .depthTest = "LessEqual", .depthWrite = "Disable" },
			{ .name = "passthrough", .blendAlpha = "passthrough", .colorWrite = "passthrough", .wireframe = "passthrough" },
			{ .name = "pixel_cost_add", .alphaTest = "Always", .blend = "Add, One, One" },
			{ .name = "premulalpha", .alphaTest = blendedGreater0, .blend = "Add, One, InvSrcAlpha", .blendAlpha = coverage,
				.depthWrite = "mtlBlendOp == Disable: Enable; passthrough", .colorWrite = offsetColor },
			{ .name = "shadowcookie_receiver", .blend = "Add, Zero, InvSrcColor", .depthTest = "LessEqual", .depthWrite = "Disable", .polygonOffset = "2" },
			{ .name = "wireframe", .alphaTest = "Always", .blend = opaque, .cullFace = "Back", .depthTest = "LessEqual", .depthWrite = "Disable",
				.colorWrite = "Enable, Disable", .polygonOffset = "2", .stencil = "Disable, Always, Zero, Zero, Zero, Always, Zero, Zero, Zero", .wireframe = "Enable" },
			{ .name = "zfeather_add", .alphaTest = blendedGreater0, .blendAlpha = additiveKeepsAlpha + opaque,
				.depthWrite = "mtlSrcBlend == One && mtlDestBlend == Zero: Enable; Disable" },
#ifdef GAME_COD5
			{ .name = "blend", .alphaTest = blendedGreater0, .blend = "Add, SrcAlpha, InvSrcAlpha", .blendAlpha = coverage, .depthWrite = "Disable",
				.colorWrite = "mtlPolygonOffset == 0: Enable, Enable; Enable, Disable" },
			{ .name = "clear_alpha", .alphaTest = "Always", .blend = opaque, .cullFace = "Back", .depthTest = "Disable", .depthWrite = "Disable",
				.colorWrite = "Disable, Enable", .polygonOffset = "0" },
			{ .name = "depth2d", .alphaTest = blendedGreater0, .blendAlpha = coverage, .depthTest = "Always", .depthWrite = "Enable", .colorWrite = offsetColor,
				.polygonOffset = "0", .stencil = stencilOff },
			{ .name = "effect_add_noztest", .alphaTest = blendedGreater0, .blendAlpha = additiveKeepsAlpha + "passthrough", .depthTest = "Disable", .depthWrite = "Disable",
				.polygonOffset = "0", .stencil = stencilOff },
			{ .name = "multiply", .alphaTest = blendedGreater0, .blend = "Add, Zero, SrcColor", .depthWrite = "Disable",
				.colorWrite = "mtlBlendOp == Disable: Enable, Enable; Enable, Disable" },
			{ .name = "skybox", .alphaTest = blendedGreater0, .blendAlpha = coverage, .colorWrite = offsetColor },
			{ .name = "stencil_test", .blendAlpha = "passthrough", .colorWrite = "passthrough",
				.stencil = "OneSided, Equal, Keep, Keep, Keep, Equal, Keep, Keep, Keep", .wireframe = "passthrough" },
			{ .name = "stencil_toggle", .alphaTest = "Always", .blend = opaque, .cullFace = "None", .depthTest = "LessEqual", .depthWrite = "Disable",
				.colorWrite = "Disable, Disable", .polygonOffset = "0", .stencil = "OneSided, Always, Keep, Keep, Invert, Always, Keep, Keep, Invert" },
			{ .name = "tree_colorpass", .alphaTest = "Always", .blendAlpha = defaultAlpha, .depthWrite = whereOpaque, .colorWrite = offsetColor },
			{ .name = "tree_zprepass", .alphaTest = "Always", .blend = opaque, .depthWrite = "Enable", .colorWrite = "Disable, Disable" },
#endif
		};

		std::vector< StateMap > maps;
		for ( const StockStateMap &stock : stockMaps )
		{
			maps.push_back( ParseStateMap( stock.name, { stock.alphaTest, stock.blend, stock.blendAlpha, stock.cullFace, stock.depthTest, stock.depthWrite,
				stock.colorWrite, stock.polygonOffset, stock.stencil, stock.wireframe } ) );
		}
		return maps;
	}

	const StateMap *FindStockStateMap( std::string_view name )
	{
		for ( const StateMap &map : StockStateMaps() )
		{
			if ( map.name == name )
				return &map;
		}
		return nullptr;
	}

	struct StateMapOfName
	{
		std::string_view technique;		// start of the technique name; the whole name when it ends in '$'
		std::string_view stateMap;
	};

	// the longest entry that fits decides, everything else uses "default"
	constexpr StateMapOfName STATE_MAP_OF_NAME[] = {
		{ "build_floatz", "build_floatz" },
		{ "build_floatz_clear", "default2d" },
		{ "build_shadowmap_color", "build_shadowmap_color" },
		{ "build_shadowmap_depth", "build_shadowmap_depth" },
		{ "build_shadowmap_model", "build_shadowmap_model" },
		{ "cinematic$", "default2d" },
		{ "clear_alpha_stencil", "clear_alpha_stencil" },
		{ "cloud", "premulalpha" },
		{ "color_", "default2d" },
		{ "dof", "default2d" },
		{ "effect_add", "effect_add" },
		{ "filter", "default2d" },
		{ "flamethrowerfx", "default2d" },
		{ "floatz", "default2d" },
		{ "glow", "default2d" },
		{ "grain", "default2d" },
		{ "motionblur", "default2d" },
		{ "objective", "objective" },
		{ "particle_blend", "default2d" },
		{ "passthru", "default2d" },
		{ "pixel_cost_add", "pixel_cost_add" },
		{ "pixel_cost_color", "default2d" },
		{ "poison", "default2d" },
		{ "post", "default2d" },
		{ "processed", "default2d" },
		{ "ps3", "default2d" },
		{ "resample", "default2d" },
		{ "revivefx", "default2d" },
		{ "shadowcookie_blur", "default2d" },
		{ "shadowcookie_display", "default2d" },
		{ "shadowcookie_receiver", "shadowcookie_receiver" },
		{ "shadowoverlay", "default2d" },
		{ "shell", "default2d" },
		{ "sky$", "color_only" },
		{ "sky_nc$", "color_only" },
		{ "small", "default2d" },
		{ "stencildisplay", "default2d" },
		{ "stencilshadow", "passthrough" },
		{ "sunpre", "additive_stencil" },
		{ "vertcol_simple2d", "default2d" },
		{ "wireframe", "wireframe" },
		{ "zfeather_add", "zfeather_add" },
		{ "zfeather_outdoor_add", "zfeather_add" },
		{ "zprepass", "nocolor" },
#ifdef GAME_COD5
		{ "build_shadowmap_treecanopy", "build_shadowmap_model" },
		{ "clear_alpha$", "clear_alpha" },
		{ "l_", "additive" },
		{ "particle_zdownsample", "depth2d" },
		{ "sky_noncubemap", "skybox" },
		{ "treecanopy", "tree_colorpass" },
		{ "water_cutaway", "stencil_toggle" },
		{ "water_dynamic", "stencil_test" },
		{ "water_dynamic_editor", "multiply" },
		{ "water_particle", "passthrough" },
		{ "zprepass_treecanopy", "tree_zprepass" },
#else
		{ "l_", "additive_stencil" },
#endif
	};

	std::string_view StateMapNameOfPass( std::string_view technique, unsigned int pass )
	{
		if ( pass == 1 && technique.starts_with( "vertcol_mul_fog" ) )
			return "multiply_fog";
#ifdef GAME_COD5
		if ( pass == 1 && technique.starts_with( "water_dynamic_editor" ) )
			return "blend";
		if ( technique.starts_with( "effect_add" ) && Contains( technique, "_refl" ) )
			return "effect_add_noztest";
		if ( technique.starts_with( "lm_" ) && Contains( technique, "_fade" ) )
			return "blend";
#endif
		if ( technique.starts_with( "lm_" ) || technique.starts_with( "lp_" ) || technique.starts_with( "lprobe_" ) )
		{
			const std::vector< std::string_view > layers = TextureLayers( technique );
			const auto isBlended = []( std::string_view layer ) { return layer.starts_with( 'b' ); };
			const bool testedThenBlended = technique.starts_with( "lm_" ) && !layers.empty() && layers[0].starts_with( 't' ) && std::any_of( layers.begin(), layers.end(), isBlended );
			return testedThenBlended || ( !layers.empty() && isBlended( layers[0] ) ) ? "premulalpha" : "default";
		}

		const StateMapOfName *best = nullptr;
		for ( const StateMapOfName &entry : STATE_MAP_OF_NAME )
		{
			const bool fits = entry.technique.ends_with( '$' ) ? technique == entry.technique.substr( 0, entry.technique.size() - 1 ) : technique.starts_with( entry.technique );
			if ( fits && ( !best || entry.technique.size() > best->technique.size() ) )
				best = &entry;
		}
		return best ? best->stateMap : "default";
	}
}

bool StateRule::Matches( const StateBits &reference ) const
{
	return ( reference[0] & testMask[0] ) == testValue[0] && ( reference[1] & testMask[1] ) == testValue[1];
}

bool StateRule::CopiesReference() const
{
	return !clear[0] && !clear[1];
}

StateBits StateBlockMask( StateBlock block )
{
	StateBits mask = {};
	for ( const StateField &field : BlockLayouts()[block].fields )
		mask[field.word] |= field.mask;
	return mask;
}

const StateRule &MatchingStateRule( const StateMap &map, StateBlock block, const StateBits &reference )
{
	const std::vector< StateRule > &rules = map.rules[block];
	size_t i = 0;
	while ( i + 1 < rules.size() && !rules[i].Matches( reference ) )
		++i;
	return rules[i];
}

StateBits ApplyStateMap( const StateMap &map, const StateBits &reference, bool forModel )
{
	StateBits result = reference;
	for ( int block = 0; block < STATE_BLOCK_COUNT; ++block )
	{
		const StateRule &rule = MatchingStateRule( map, static_cast< StateBlock >( block ), reference );
		for ( int word = 0; word < 2; ++word )
			result[word] = ( result[word] & ~rule.clear[word] ) | rule.set[word];
	}
	if ( !forModel && ( result[1] & GFXS1_POLYGON_OFFSET_MASK ) == GFXS1_POLYGON_OFFSET_1 )
		result[1] &= ~GFXS1_POLYGON_OFFSET_MASK;
	return result;
}

std::string StateMapText( const StateMap &map )
{
	std::string text;
	for ( int block = 0; block < STATE_BLOCK_COUNT; ++block )
	{
		text += block ? "\n" : "";
		text += std::string( BlockLayouts()[block].name ) + "\n{\n";
		for ( std::string_view rule : Split( map.blocks[block], ";" ) )
		{
			const std::vector< std::string_view > parts = Split( rule, ":" );
			if ( parts.size() == 1 )
				text += "\tdefault:\n";
			for ( size_t i = 0; i + 1 < parts.size(); ++i )
				text += "\t" + std::string( parts[i] ) + ":\n";
			std::string values( parts.back() );
			if ( block == STATE_STENCIL && values != "passthrough" )
			{
				// one line for each side
				const size_t front = values.find( ", " );
				size_t back = front;
				for ( int value = 0; value < 4; ++value )
					back = values.find( ", ", back + 1 );
				values.replace( back + 1, 1, "\n\t\t" );
				values.replace( front + 1, 1, "\n\t\t" );
			}
			text += "\t\t" + values + ";\n";
		}
		text += "}\n";
	}
	return text;
}

const std::vector< StateMap > &StockStateMaps()
{
	static const std::vector< StateMap > maps = MakeStockStateMaps();
	return maps;
}

const StateMap *StockStateMapOfPass( std::string_view technique, unsigned int pass )
{
	return FindStockStateMap( StateMapNameOfPass( technique, pass ) );
}

const StateMap *StockStateMapOfType( std::string_view techSet, bool forModel, int techniqueType )
{
	const bool isLit = techSet.starts_with( "l_" ) || techSet.starts_with( "ambient_" );
	const bool isAdditive = Contains( techSet, "_add" ) && !techSet.starts_with( "particle_cloud" ) && !techSet.starts_with( "sky" );
	switch ( techniqueType )
	{
	case TECHNIQUE_DEPTH_PREPASS:
		return FindStockStateMap( "nocolor" );
	case TECHNIQUE_BUILD_FLOAT_Z:
		return FindStockStateMap( "build_floatz" );
	case TECHNIQUE_BUILD_SHADOWMAP_DEPTH:
		return FindStockStateMap( forModel ? "build_shadowmap_model" : "build_shadowmap_depth" );
	case TECHNIQUE_BUILD_SHADOWMAP_COLOR:
		return FindStockStateMap( "build_shadowmap_color" );
	case TECHNIQUE_WIREFRAME_SOLID:
		return FindStockStateMap( "wireframe" );
	case TECHNIQUE_SHADOWCOOKIE_CASTER:
		return FindStockStateMap( "default" );
	case TECHNIQUE_SHADOWCOOKIE_RECEIVER:
		return FindStockStateMap( "shadowcookie_receiver" );
#ifdef GAME_COD5
	case TECHNIQUE_EMISSIVE_REFLECTED:
		if ( isAdditive )
			return FindStockStateMap( "effect_add_noztest" );
		break;
	case TECHNIQUE_LIT_FADE:
	case TECHNIQUE_LIT_SUN_FADE:
	case TECHNIQUE_LIT_SUN_SHADOW_FADE:
	case TECHNIQUE_LIT_SPOT_FADE:
	case TECHNIQUE_LIT_SPOT_SHADOW_FADE:
	case TECHNIQUE_LIT_OMNI_FADE:
	case TECHNIQUE_LIT_OMNI_SHADOW_FADE:
		if ( isLit )
			return FindStockStateMap( "blend" );
		break;
#endif
	}
	if ( techniqueType >= TECHNIQUE_LIGHT_SPOT && techniqueType < TECHNIQUE_FAKELIGHT_NORMAL )
		return StockStateMapOfPass( "l_", 0 );
	if ( isLit )
	{
		const bool isLitType = techniqueType >= TECHNIQUE_LIT_BEGIN && techniqueType < TECHNIQUE_LIT_END;
		return isLitType ? StockStateMapOfPass( "lm_" + std::string( techSet ), 0 ) : FindStockStateMap( "default" );
	}
	if ( isAdditive )
		return FindStockStateMap( Contains( techSet, "zfeather" ) ? "zfeather_add" : "effect_add" );
	return techSet == "2d" ? FindStockStateMap( "default2d" ) : StockStateMapOfPass( techSet, 0 );
}

namespace
{
	std::string ValueText( StateBlock block, const StateBits &bits )
	{
		std::string text;
		for ( const StateField &field : BlockLayouts()[block].fields )
			text += ( text.empty() ? "" : ", " ) + std::string( ValueName( field, bits ) );
		return text;
	}

	StateBits Masked( const StateBits &bits, const StateBits &mask )
	{
		return { bits[0] & mask[0], bits[1] & mask[1] };
	}

	std::string ConditionText( const StateBits &reference, std::span< const StateField > fields )
	{
		std::string text;
		for ( const StateField &field : fields )
			text += ( text.empty() ? "" : " && " ) + std::string( field.condition ) + " == " + ValueName( field, reference );
		return text;
	}
}

bool MakeStateMap( std::string_view name, std::span< const StateSample > samples, StateMap &map )
{
	// conditions only name the fields in which the samples differ
	std::vector< StateField > differing;
	for ( const StateField &field : CONDITION_FIELDS )
	{
		if ( std::any_of( samples.begin(), samples.end(), [&]( const StateSample &sample ) {
				return ( sample.reference[field.word] ^ samples[0].reference[field.word] ) & field.mask; } ) )
			differing.push_back( field );
	}

	std::array< std::string, STATE_BLOCK_COUNT > blocks;
	for ( int i = 0; i < STATE_BLOCK_COUNT; ++i )
	{
		const StateBlock block = static_cast< StateBlock >( i );
		const StateBits mask = StateBlockMask( block );
		const bool copies = std::all_of( samples.begin(), samples.end(),
			[&]( const StateSample &sample ) { return Masked( sample.result, mask ) == Masked( sample.reference, mask ); } );
		const bool constant = std::all_of( samples.begin(), samples.end(),
			[&]( const StateSample &sample ) { return Masked( sample.result, mask ) == Masked( samples[0].result, mask ); } );
		if ( copies )
			blocks[i] = "passthrough";
		else if ( constant )
			blocks[i] = ValueText( block, samples[0].result );
		else
		{
			std::vector< std::string > rules;
			for ( const StateSample &sample : samples )
			{
				const std::string rule = ConditionText( sample.reference, differing ) + ": " + ValueText( block, sample.result ) + "; ";
				if ( std::find( rules.begin(), rules.end(), rule ) == rules.end() )
					rules.push_back( rule );
			}
			for ( const std::string &rule : rules )
				blocks[i] += rule;
			blocks[i] += "passthrough";
		}
	}
	map = ParseStateMap( name, blocks );
	return std::all_of( samples.begin(), samples.end(),
		[&]( const StateSample &sample ) { return ApplyStateMap( map, sample.reference, true ) == sample.result; } );
}

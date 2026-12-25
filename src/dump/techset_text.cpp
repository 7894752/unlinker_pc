/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "techset_text.h"
#include "engine.h"
#include "technique_name.h"

#include <algorithm>
#include <vector>

namespace
{
	using TypeList = std::vector< std::string >;

	// the lights of the "lit" types
	const TypeList LIGHTS = { "", " sun", " sun shadow", " spot", " spot shadow", " omni", " omni shadow" };

	bool StartsWithAny( std::string_view text, std::initializer_list< std::string_view > prefixes )
	{
		return std::any_of( prefixes.begin(), prefixes.end(), [&]( std::string_view prefix ) { return text.starts_with( prefix ); } );
	}

	void Append( TypeList &order, const TypeList &types )
	{
		order.insert( order.end(), types.begin(), types.end() );
	}

	void MoveToEnd( TypeList &order, const TypeList &types )
	{
		for ( const std::string &type : types )
			std::erase( order, type );
		Append( order, types );
	}

	// the sets whose types for burnt characters stand behind all others
	bool HasCharredTypesApart( std::string_view base )
	{
		return Contains( base, "clothcharr" ) || base.starts_with( "unlit" ) || base == "treecanopy";
	}

	void AppendLitTypes( TypeList &order, std::string_view base, bool isCharred )
	{
		if ( !HasCharredTypesApart( base ) && ( isCharred || StartsWithAny( base, { "l_sm_", "l_hsm_" } ) ) )
		{
			for ( const std::string &light : LIGHTS )
				Append( order, { "lit" + light, "lit" + light + " charred", "lit" + light + " fade" } );
		}
		else
		{
			Append( order, { "lit", "lit fade" } );
			for ( const std::string light : { " sun", " spot", " omni" } )
				Append( order, { "lit" + light, "lit" + light + " shadow", "lit" + light + " fade", "lit" + light + " shadow fade" } );
			for ( const std::string &light : LIGHTS )
				order.push_back( "lit" + light + " charred" );
		}
		for ( const std::string &light : LIGHTS )
			order.push_back( "lit instanced" + light );
	}

	void AppendLightTypes( TypeList &order, std::string_view base )
	{
#ifdef GAME_COD4
		const bool omniFirst = base != "tools";
#else
		const bool omniFirst = false;
#endif
		if ( omniFirst )
			Append( order, { "light omni", "light spot", "light spot shadow" } );
		else if ( Contains( base, "clothcharr" ) )
			Append( order, { "light spot", "light omni", "light spot shadow", "light spot charred", "light omni charred", "light spot shadow charred" } );
		else
			Append( order, { "light spot", "light spot charred", "light omni", "light omni charred", "light spot shadow", "light spot shadow charred" } );
	}

	bool HasShadowmapsFirst( [[maybe_unused]] std::string_view base )
	{
#ifdef GAME_COD4
		return true;
#else
		return Contains( base, "_eyeball" ) || Contains( base, "_clothwet" ) || Contains( base, "_clothcharr" ) || StartsWithAny( base, { "cooktorrance", "rope" } );
#endif
	}

	TypeList OrderOfTypes( std::string_view base, const TechniquesByType &techniques )
	{
		const TypeList shadowmaps = { "build shadowmap depth", "build shadowmap color" };
		const bool isCloud = base == "particle_cloud" || base.starts_with( "particle_cloud_" );
		if ( base == "depthprepass" )
			return { "depth prepass", "build floatz", "build shadowmap depth", "build shadowmap color" };

		TypeList order;
		if ( techniques.count( "debug bumpmap" ) || base == "tools" )
			order = { "fakelight normal", "fakelight view", "case texture", "shaded wireframe", "solid wireframe" };
		else
			order = { "shaded wireframe", "solid wireframe", "emissive reflected", "fakelight normal", "fakelight view" };
		Append( order, { "debug bumpmap", "debug bumpmap instanced", "depth prepass" } );
		if ( HasShadowmapsFirst( base ) )
			Append( order, shadowmaps );
		order.push_back( "build floatz" );
		if ( !HasShadowmapsFirst( base ) )
			Append( order, shadowmaps );
		if ( isCloud )
			Append( order, { "emissive shadow", "unlit", "emissive" } );
		else if ( base.starts_with( "effect_zfeather" ) || base == "laser" || base == "post_light" )
			Append( order, { "unlit", "emissive", "emissive shadow" } );
		else
			Append( order, { "unlit", "emissive shadow", "emissive" } );
		AppendLitTypes( order, base, techniques.count( "lit charred" ) != 0 );
		AppendLightTypes( order, base );
		Append( order, { "sunlight preview", "shadowcookie caster", "shadowcookie receiver" } );

		if ( StartsWithAny( base, { "unlit_alphatest", "unlit_replace" } ) )
			MoveToEnd( order, { "depth prepass", "build floatz" } );
		else if ( base.starts_with( "water" ) )
			MoveToEnd( order, { "build floatz" } );
		else if ( base == "shadowcaster" )
			MoveToEnd( order, shadowmaps );
		return order;
	}

	// the types of the set in the order of the file
	TypeList SortedTypes( std::string_view base, const TechniquesByType &techniques )
	{
		TypeList types = OrderOfTypes( base, techniques );
		std::erase_if( types, [&]( const std::string &type ) { return !techniques.count( type ); } );
		for ( const auto &[type, technique] : techniques )
		{
			if ( std::find( types.begin(), types.end(), type ) == types.end() )
				types.push_back( type );
		}
		return types;
	}

	// Types with the same technique stand together. The generator puts an empty line between the ones that it takes from different lists.
	enum TypeSource { SOURCE_MAIN, SOURCE_INSTANCED, SOURCE_CHARRED, SOURCE_EMISSIVE };

	TypeSource SourceOfType( std::string_view base, const std::string &type )
	{
		if ( base.starts_with( "particle_cloud" ) )
			return type == "emissive shadow" ? SOURCE_MAIN : SOURCE_EMISSIVE;
#ifdef GAME_COD5
		if ( base.starts_with( "water" ) )
			return SOURCE_MAIN;
#endif
		if ( type.starts_with( "lit instanced" ) )
			return SOURCE_INSTANCED;
		if ( type.starts_with( "lit" ) && type.ends_with( " charred" ) && HasCharredTypesApart( base ) )
			return SOURCE_CHARRED;
		return type == "emissive" || type == "emissive shadow" ? SOURCE_EMISSIVE : SOURCE_MAIN;
	}

	std::vector< TypeList > TypeBlocks( std::string_view base, const TypeList &types )
	{
		std::vector< TypeList > blocks;
		for ( size_t i = 0; i < types.size(); ++i )
		{
			if ( !i || SourceOfType( base, types[i] ) != SourceOfType( base, types[i - 1] ) )
				blocks.emplace_back();
			blocks.back().push_back( types[i] );
		}

		// Unlit sets use the unlit technique for all lights and name its own type an extra time
		const auto unlit = std::find( blocks[0].begin(), blocks[0].end(), "unlit" );
		const bool isLitToo = std::find( blocks[0].begin(), blocks[0].end(), "lit" ) != blocks[0].end();
		if ( base.starts_with( "unlit" ) && !StartsWithAny( base, { "unlit_alphatest", "unlit_replace", "unlit_blend" } ) && unlit != blocks[0].end() && isLitToo )
			blocks.insert( blocks.begin(), TypeList( blocks[0].begin(), unlit + 1 ) );
		return blocks;
	}

	std::string TypeLines( const TypeList &types )
	{
		std::string text;
		for ( const std::string &type : types )
			text += "\"" + type + "\":\n";
		return text;
	}

	std::string TypesWithTechnique( std::string_view base, const TypeList &types, const std::string &technique )
	{
		const std::string value = "\t" + technique + ";\n\n";
		const std::vector< TypeList > blocks = TypeBlocks( base, types );
		std::string text;
		if ( base.starts_with( "effect_zfeather" ) && blocks.size() == 2 && SourceOfType( base, blocks[1][0] ) == SOURCE_EMISSIVE )
		{
			text = TypeLines( blocks[0] ) + "\n";
			for ( const std::string &type : blocks[1] )
				text += TypeLines( { type } ) + value;
			return text;
		}
		for ( size_t i = 0; i < blocks.size(); ++i )
		{
			text += TypeLines( blocks[i] );
			if ( blocks.size() > 1 && !( i && base.starts_with( "particle_cloud" ) ) )
				text += "\n";
		}
		return text + value;
	}
}

const char *TechniqueTypeName( int techniqueType )
{
	constexpr const char *NAMES[] = {
		"depth prepass", "build floatz", "build shadowmap depth", "build shadowmap color", "unlit", "emissive", "emissive shadow",
#ifdef GAME_COD5
		"emissive reflected",
		"lit", "lit fade", "lit sun", "lit sun fade", "lit sun shadow", "lit sun shadow fade", "lit spot", "lit spot fade", "lit spot shadow", "lit spot shadow fade",
		"lit omni", "lit omni fade", "lit omni shadow", "lit omni shadow fade",
		"lit charred", "lit fade charred", "lit sun charred", "lit sun fade charred", "lit sun shadow charred", "lit sun shadow fade charred", "lit spot charred",
		"lit spot fade charred", "lit spot shadow charred", "lit spot shadow fade charred", "lit omni charred", "lit omni fade charred", "lit omni shadow charred",
		"lit omni shadow fade charred",
#else
		"lit", "lit sun", "lit sun shadow", "lit spot", "lit spot shadow", "lit omni", "lit omni shadow",
#endif
		"lit instanced", "lit instanced sun", "lit instanced sun shadow", "lit instanced spot", "lit instanced spot shadow", "lit instanced omni",
		"lit instanced omni shadow",
		"light spot", "light omni", "light spot shadow",
#ifdef GAME_COD5
		"light spot charred", "light omni charred", "light spot shadow charred",
#endif
		"fakelight normal", "fakelight view", "sunlight preview", "case texture", "solid wireframe", "shaded wireframe", "shadowcookie caster", "shadowcookie receiver",
		"debug bumpmap", "debug bumpmap instanced",
	};
	static_assert( std::size( NAMES ) == TECHNIQUE_COUNT );
	return techniqueType >= 0 && techniqueType < TECHNIQUE_COUNT ? NAMES[techniqueType] : nullptr;
}

void RestoreEditorTechniques( std::string_view techSet, TechniquesByType &techniques )
{
	const std::string_view base = BaseTechniqueSetName( techSet );
	const std::string_view solidWireframe = "wireframe_solid";
	const auto wireframe = techniques.find( "solid wireframe" );
	const bool hasWireframe = wireframe != techniques.end() && wireframe->second.starts_with( solidWireframe );
	// the end of the technique names stands for the geometry
	std::string geometry = hasWireframe ? wireframe->second.substr( solidWireframe.size() ) : std::string();
	const std::vector< std::string_view > layers = TextureLayers( base );
	const bool isBumpmapped = techniques.count( "debug bumpmap" ) != 0;

	const bool isShadedInEditor = isBumpmapped || base.starts_with( "sky" ) || base == "default" || base == "tools" || base == "reflexsight" || base == "cloud"
		|| base == "water_dynamic";
	if ( hasWireframe && isShadedInEditor )
		techniques.emplace( "shaded wireframe", "wireframe_shaded" + geometry );

	if ( ( isBumpmapped || base == "tools" ) && hasWireframe && layers.size() < 2 )
	{
		const auto remove = [&geometry]( std::string_view part ) {
			const size_t pos = geometry.find( part );
			if ( pos != std::string::npos )
				geometry.erase( pos, part.size() );
		};
		remove( "_skin" );
		const std::string detail = !layers.empty() && Contains( layers[0], "d0" ) ? "_d0" : "";
		techniques.emplace( "fakelight normal", "fakelight_normal" + detail + geometry );
		techniques.emplace( "fakelight view", "fakelight_view" + detail + geometry );
		remove( "_flag" );
		if ( base != "tools" && base != "treecanopy" && !base.starts_with( "water" ) )
			techniques.emplace( "case texture", "case_texture" + geometry );
		if ( layers.size() == 1 )
		{
			// shader model 2 has no specular map in the preview of the sun
			std::string_view layer = layers[0];
			if ( techSet.starts_with( "sm2/" ) && layer.ends_with( "s0" ) )
				layer.remove_suffix( 2 );
			techniques.emplace( "sunlight preview", "sunpre_" + std::string( layer ) + geometry );
		}
	}
}

std::string TechniqueSetText( std::string_view techSet, const TechniquesByType &techniques )
{
	const std::string_view base = BaseTechniqueSetName( techSet );
	const TypeList types = SortedTypes( base, techniques );
	std::string text;
	for ( size_t first = 0; first < types.size(); )
	{
		const std::string &technique = techniques.find( types[first] )->second;
		size_t end = first;
		while ( end < types.size() && techniques.find( types[end] )->second == technique )
			++end;
		text += TypesWithTechnique( base, TypeList( types.begin() + first, types.begin() + end ), technique );
		first = end;
	}
	if ( text.ends_with( "\n\n" ) )
		text.pop_back();
	return text;
}

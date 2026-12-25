/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "technique_text.h"
#include "engine.h"

#include <algorithm>

namespace
{
	// The order of the arguments in the original files. An empty line separates the groups; the first group exists for every texture layer.
	const std::vector< std::vector< std::string_view > > ARGUMENT_GROUPS = {
		{ "fogColor", "colorMapSampler", "colorTint", "detailMapSampler", "detailScale", "featherParms", "outdoorMapSampler", "shadowCookieSampler",
			"caseTextureSampler", "resampleSceneConsts", "skyMapSampler", "cloudLiningColor", "normalMapSampler", "specularMapSampler", "refractSampler",
			"lightsSampler", "envMapParms", "dynamicFoliageFlexibility", "eyeOffsetParms", "falloffParms", "falloffBeginColor", "falloffEndColor",
			"distortionScale", "uvScroll" },
#ifdef GAME_COD5
		{ "clothcharrMaskMapScale", "clothcharrMaskMap_Sampler" },
		{ "clothcharrColorMapScale", "clothcharrEmberColorAndBrightness" },
		{ "clothcharrColorMap_Sampler", "clothcharrNormalMap_Sampler" },
		{ "subLayerMultiplySampler", "subLayerBaseSampler" },
		{ "uvSubLayerMultiplyScroll", "uvSubLayerBaseScroll" },
		{ "cwWetColor", "cwWaterLevelHeight", "cwWetSpecularity", "cwEnvMapParms", "cwWetnessInvert" },
		{ "cwWetnessMap_Sampler", "cwWetCosineMap_Sampler", "colorDetailScale", "colorDetailMapSampler" },
		{ "specDetailScale", "specDetailMapSampler" },
		{ "eyeballGlossScale", "eyeballEyeScale", "eyeballEyeCenter" },
		{ "eyeballGlossMap_Sampler", "eyeballSphereMap_Sampler" },
		{ "waterColor", "waterParams", "waterScroll0", "waterScroll1", "waterScroll2", "waterSkyColor", "waterGroundColor", "waterSunValues" },
		{ "oceanFoamValues", "oceanShoreValues", "oceanBumpValues" },
		{ "treeCanopyScatterColor", "treeCanopyLightingAmount", "treeCanopyMinimumSway", "treeCanopyScaleRotationAngles", "treeCanopyAmbientOcclusion" },
		{ "cloudLightColor", "cloudDarkColor", "cloudLiningSize" },
#endif
	};
	const std::vector< std::string_view > LAYER_ARGUMENTS = {
		"colorMapSampler", "colorTint", "detailMapSampler", "detailScale", "normalMapSampler", "specularMapSampler", "envMapParms",
	};
	constexpr int AFTER_LAYERS = 10;

	// what the generator does differently depending on the first part of the technique name
	struct TechniqueStyle
	{
		explicit TechniqueStyle( std::string_view name ) :
			prefix( name.substr( 0, name.find( '_' ) ) ),
			isLight( prefix == "l" ),
			isLit( isLight || prefix == "lm" || prefix == "lp" || prefix == "lprobe" || prefix == "sunpre" )
		{
		}

		std::string_view prefix;
		bool isLight;		// adds one light
		bool isLit;
	};

	struct ArgumentPlace
	{
		int layer = 0;
		size_t group = 0;
		ptrdiff_t position = 0;

		auto operator<=>( const ArgumentPlace &other ) const = default;
	};

	ArgumentPlace PlaceInGroups( std::string_view parameter )
	{
		for ( size_t group = 0; group < ARGUMENT_GROUPS.size(); ++group )
		{
			const auto found = std::find( ARGUMENT_GROUPS[group].begin(), ARGUMENT_GROUPS[group].end(), parameter );
			if ( found != ARGUMENT_GROUPS[group].end() )
				return { group ? AFTER_LAYERS : 0, group, found - ARGUMENT_GROUPS[group].begin() };
		}
		return { AFTER_LAYERS, ARGUMENT_GROUPS.size(), 0 };
	}

	ArgumentPlace PlaceOfArgument( std::string_view parameter, const TechniqueStyle &style )
	{
		if ( style.isLight && parameter == "clothcharrMaskMap_Sampler" )
			return { AFTER_LAYERS, PlaceInGroups( "clothcharrColorMap_Sampler" ).group, -1 };
		if ( style.isLight && parameter == "clothcharrMaskMapScale" )
			return { AFTER_LAYERS, PlaceInGroups( "clothcharrColorMapScale" ).group, -1 };
		if ( style.prefix == "zfeather" && parameter == "eyeOffsetParms" )
			return { 0, 0, static_cast< ptrdiff_t >( ARGUMENT_GROUPS[0].size() ) };

		if ( !parameter.empty() && parameter.back() >= '0' && parameter.back() <= '9' )
		{
			const std::string_view base = parameter.substr( 0, parameter.size() - 1 );
			if ( std::find( LAYER_ARGUMENTS.begin(), LAYER_ARGUMENTS.end(), base ) != LAYER_ARGUMENTS.end() )
				return { parameter.back() - '0', 0, PlaceInGroups( base ).position };
		}
		return PlaceInGroups( parameter );
	}

	std::vector< ShaderArgumentLine > SortedArguments( std::vector< ShaderArgumentLine > arguments, const TechniqueStyle &style )
	{
		std::stable_sort( arguments.begin(), arguments.end(), [&]( const ShaderArgumentLine &a, const ShaderArgumentLine &b ) {
			return PlaceOfArgument( a.parameter, style ) < PlaceOfArgument( b.parameter, style ); } );
		return arguments;
	}

	std::string ArgumentText( const ShaderArgumentLine &argument )
	{
		return "\t\t" + argument.parameter + " = " + argument.source + ";\n";
	}

	std::string VertexShaderText( [[maybe_unused]] std::string_view technique, const TechniqueShader &shader, const TechniqueStyle &style )
	{
		std::string text = "\tvertexShader " + shader.version + " \"" + shader.name + "\"\n\t{\n";
		for ( const ShaderArgumentLine &argument : SortedArguments( shader.arguments, style ) )
			text += ArgumentText( argument );
#ifdef GAME_COD5
		if ( technique.starts_with( "build_floatz" ) || technique.starts_with( "vertcol_simple" ) )
			text += "\n";
#endif
		return text + "\t}\n";
	}

	std::string PixelShaderText( const TechniqueShader &shader, const TechniqueStyle &style )
	{
		std::string text = "\tpixelShader " + shader.version + " \"" + shader.name + "\"\n\t{\n";
		const std::vector< ShaderArgumentLine > arguments = SortedArguments( shader.arguments, style );
		std::pair< int, size_t > lastGroup;
		for ( size_t i = 0; i < arguments.size(); ++i )
		{
			const ArgumentPlace place = PlaceOfArgument( arguments[i].parameter, style );
			// only the lit techniques separate the texture layers
			const std::pair< int, size_t > group( style.isLit || place.group ? place.layer : 0, place.group );
			if ( i && group != lastGroup )
				text += "\n";
			lastGroup = group;
			text += ArgumentText( arguments[i] );
		}
		if ( !arguments.empty() && style.isLit && !( style.isLight && lastGroup.second ) )
		{
			const std::string &last = arguments.back().parameter;
			if ( last != "specDetailMapSampler" && last != "eyeballSphereMap_Sampler" )
				text += "\n";
		}
		return text + "\t}\n";
	}

	bool NormalComesLast( std::string_view technique, const TechniqueStyle &style )
	{
		const auto has = [&]( std::string_view part ) { return technique.find( part ) != std::string_view::npos; };
		return style.prefix == "sunpre" || style.prefix == "objective" || has( "_falloff" ) || ( ( style.prefix == "wireframe" || style.prefix == "vcsh" ) && has( "_flag" ) );
	}

	std::string StreamsText( std::string_view technique, const TechniqueStyle &style, std::vector< TechniqueStream > streams )
	{
		const bool normalLast = NormalComesLast( technique, style );
		const auto isNormal = []( const TechniqueStream &stream ) { return std::string_view( StreamDestinationName( stream.destination ) ) == "normal"; };
		std::stable_sort( streams.begin(), streams.end(), [&]( const TechniqueStream &a, const TechniqueStream &b ) {
			return std::make_pair( normalLast && isNormal( a ), a.destination ) < std::make_pair( normalLast && isNormal( b ), b.destination ); } );

		std::string text;
		std::string_view previous;
		for ( const TechniqueStream &stream : streams )
		{
			const std::string_view destination = StreamDestinationName( stream.destination );
			if ( destination == "blendweight" || ( style.isLight && destination == "texcoord[3]" && ( previous == "texcoord[0]" || previous == "texcoord[2]" ) ) )
				text += "\n";
			text += "\tvertex." + std::string( destination ) + " = code." + StreamSourceName( stream.source ) + ";\n";
			previous = destination;
		}
		return text;
	}
}

const char *StreamSourceName( uint8_t source )
{
	constexpr const char *NAMES[] = {
		"position", "color", "texcoord[0]", "normal", "tangent", "texcoord[1]", "texcoord[2]", "normalTransform[0]", "normalTransform[1]",
#ifdef GAME_COD5
		"blendweight",
#endif
	};
	return source < std::size( NAMES ) ? NAMES[source] : nullptr;
}

const char *StreamDestinationName( uint8_t destination )
{
	constexpr const char *NAMES[] = {
		"position", "normal", "color[0]", "color[1]",
#ifdef GAME_COD5
		"depth",
#endif
		"texcoord[0]", "texcoord[1]", "texcoord[2]", "texcoord[3]", "texcoord[4]", "texcoord[5]", "texcoord[6]", "texcoord[7]",
#ifdef GAME_COD5
		"blendweight",
#endif
	};
	return destination < std::size( NAMES ) ? NAMES[destination] : nullptr;
}

std::string TechniqueText( std::string_view name, const std::vector< TechniquePass > &passes )
{
	const TechniqueStyle style( name );
	std::string text;
	for ( const TechniquePass &pass : passes )
	{
		text += "{\n";
		if ( style.prefix == "lp" || style.prefix == "lprobe" )
			text += "\n";
		text += std::string( style.prefix == "zfeather" ? "\t\t" : "\t" ) + "stateMap \"" + pass.stateMap + "\";\n\n";
		text += VertexShaderText( name, pass.vertexShader, style ) + "\n";
		text += PixelShaderText( pass.pixelShader, style ) + "\n";
		text += StreamsText( name, style, pass.streams ) + "\n}\n";
	}
	return text;
}

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "shader_arguments.h"
#include "technique_name.h"
#include "engine.h"
#include "material_format.h"
#include "text_format.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace
{
	// MaterialShaderArgument::type
	enum
	{
		MTL_ARG_MATERIAL_VERTEX_CONST = 0,
		MTL_ARG_LITERAL_VERTEX_CONST = 1,
		MTL_ARG_MATERIAL_PIXEL_SAMPLER = 2,
		MTL_ARG_CODE_VERTEX_CONST = 3,
		MTL_ARG_CODE_PIXEL_SAMPLER = 4,
		MTL_ARG_CODE_PIXEL_CONST = 5,
		MTL_ARG_MATERIAL_PIXEL_CONST = 6,
		MTL_ARG_LITERAL_PIXEL_CONST = 7,
	};

	// A value that the engine gives to shaders: its name in technique files, and the name of the parameters that get it by themselves
	struct EngineValue
	{
		constexpr EngineValue( const char *name, uint32_t count = 1 ) : source( name ), parameter( name ), count( count ) {}
		constexpr EngineValue( const char *source, const char *parameter ) : source( source ), parameter( parameter ), count( 1 ) {}

		const char *source;
		const char *parameter;
		uint32_t count;
	};

	// in the order of the numbers in a fastfile
	constexpr EngineValue ENGINE_CONSTANTS[] = {
		{ "light.position", "lightPosition" },
		{ "light.diffuse", "lightDiffuse" },
		{ "light.specular", "lightSpecular" },
		{ "light.spotDir", "lightSpotDir" },
		{ "light.spotFactors", "lightSpotFactors" },
		{ "nearPlane.org", "nearPlaneOrg" },
		{ "nearPlane.dx", "nearPlaneDx" },
		{ "nearPlane.dy", "nearPlaneDy" },
		"shadowParms",
		"shadowmapPolygonOffset",
		"renderTargetSize",
		{ "light.falloffPlacement", "lightFalloffPlacement" },
		"dofEquationViewModelAndFarBlur",
		"dofEquationScene",
		"dofLerpScale",
		"dofLerpBias",
		"dofRowDelta",
		"particleCloudColor",
		"gameTime",
#ifdef GAME_COD5
		"alphaFade",
#endif
		"pixelCostFracs",
		"pixelCostDecode",
		{ "filterTap", 8 },
		"colorMatrixR",
		"colorMatrixG",
		"colorMatrixB",
		"shadowmapSwitchPartition",
		"shadowmapScale",
		"zNear",
		{ "sun.position", "sunPosition" },
		{ "sun.diffuse", "sunDiffuse" },
		{ "sun.specular", "sunSpecular" },
		"lightingLookupScale",
		"debugBumpmap",
		"materialColor",
		"fogConsts",
		"fogColor",
		"glowSetup",
		"glowApply",
		"colorBias",
		"colorTintBase",
		"colorTintDelta",
		"outdoorFeatherParms",
#ifdef GAME_COD5
		"skyTransition",
#endif
		"envMapParms",
		{ nullptr, "spotShadowmapPixelAdjust" },
		"clipSpaceLookupScale",
		"clipSpaceLookupOffset",
		"particleCloudMatrix",
		"depthFromClip",
		{ "codeMeshArg", 2 },
		"baseLightingCoords",
#ifdef GAME_COD5
		"windDirection",
		"waterParms",
		"grassParms",
		"grassForce0",
		"grassForce1",
		"grassForce0Ex",
		"grassForce1Ex",
		"grassWindForce0",
		"motionblurDirectionAndMagnitude",
		"flameDistortion",
		"bloomScale",
		"overlayTexCoord",
		"colorBias1",
		"colorTintBase1",
		"colorTintDelta1",
		"fadeEffect",
		"viewportDimensions",
		"framebufferRead",
		{ "variantWindSpring", 16 },
		"destructibleParms",
		"cloudWorldArea",
		"waterScroll",
		"crossFadeAlpha",
		"__characterCharredAmount",
		"treeCanopyParms",
		"marksHitNormal",
		"postFxControl0",
		"postFxControl1",
		"cinematicBlurBox",
		"cinematicBlurBox2",
#endif
	};

	// The matrices follow the other constants. Each of them has four forms.
	constexpr const char *ENGINE_MATRICES[] = {
		"World", "View", "Projection", "WorldView", "ViewProjection", "WorldViewProjection", "ShadowLookup", "WorldOutdoorLookup",
#ifdef GAME_COD5
		"ModelWorldToObject",
#endif
	};
	constexpr const char *MATRIX_FORMS[] = { "", "inverse", "transpose", "inverseTranspose" };
	constexpr uint32_t MATRIX_FORM_TRANSPOSED = 2;
	constexpr uint32_t MATRIX_ROWS = 4;

	constexpr EngineValue ENGINE_SAMPLERS[] = {
		{ "black", nullptr },
		{ "white", nullptr },
		{ "identityNormalMap", nullptr },
		{ nullptr, "modelLightingSampler" },
		{ "lightmap.primary", "lightmapSamplerPrimary" },
		{ "lightmap.secondary", "lightmapSamplerSecondary" },
		{ "shadowCookie", "shadowCookieSampler" },
		{ "shadowmapSun", "shadowmapSamplerSun" },
		{ "shadowmapSpot", "shadowmapSamplerSpot" },
		{ "feedback", "feedbackSampler" },
		{ "resolvedPostSun", nullptr },
		{ "resolvedScene", nullptr },
#ifdef GAME_COD5
		{ "postEffectSrc", nullptr },
		{ "postEffectGodRays", nullptr },
#endif
		{ "postEffect0", nullptr },
		{ "postEffect1", nullptr },
		{ "sky", nullptr },
		{ "light.attenuation", "attenuationSampler" },
		{ "dynamicShadow", "dynamicShadowSampler" },
		{ "outdoor", nullptr },
		{ "floatZ", "floatZSampler" },
		{ "processedFloatZ", "processedFloatZSampler" },
		{ "rawFloatZ", "rawFloatZSampler" },
#ifdef GAME_COD5
		"halfParticleColorSampler",
		"halfParticleDepthSampler",
#endif
		{ "caseTexture", nullptr },
		{ nullptr, "cinematicYSampler" },
		{ nullptr, "cinematicCrSampler" },
		{ nullptr, "cinematicCbSampler" },
		{ nullptr, "cinematicASampler" },
		{ nullptr, "reflectionProbeSampler" },
#ifdef GAME_COD5
		{ nullptr, "terrainScorchTextureSampler0" },
		{ nullptr, "terrainScorchTextureSampler1" },
		{ nullptr, "terrainScorchTextureSampler2" },
		{ nullptr, "terrainScorchTextureSampler3" },
		{ nullptr, "terrainScorchTextureSampler4" },
#endif
	};

	constexpr uint32_t FirstMatrix()
	{
		uint32_t count = 0;
		for ( const EngineValue &value : ENGINE_CONSTANTS )
			count += value.count;
		return count;
	}
	constexpr uint32_t FIRST_MATRIX = FirstMatrix();
	constexpr uint32_t MATRIX_COUNT = static_cast< uint32_t >( std::size( ENGINE_MATRICES ) * std::size( MATRIX_FORMS ) );

	std::string MatrixName( uint32_t matrix )
	{
		const std::string base = std::string( ENGINE_MATRICES[matrix / std::size( MATRIX_FORMS )] ) + "Matrix";
		const std::string form = MATRIX_FORMS[matrix % std::size( MATRIX_FORMS )];
		if ( !form.empty() )
			return form + base;
		return static_cast< char >( std::tolower( base[0] ) ) + base.substr( 1 );
	}

	// what a register of a shader gets its value from
	struct RegisterSource
	{
		enum Kind { NONE, MATERIAL, LITERAL, ENGINE };

		Kind kind = NONE;
		uint32_t index = 0;				// hash of the material parameter, number of the engine value
		uint32_t row = 0;				// of an engine matrix
		std::array< float, 4 > literal = {};

		bool operator==( const RegisterSource &other ) const = default;
	};

	RegisterSource SourceOfArgument( const MaterialShaderArgument &argument, uint32_t reg )
	{
		RegisterSource source;
		switch ( argument.type )
		{
		case MTL_ARG_MATERIAL_VERTEX_CONST:
		case MTL_ARG_MATERIAL_PIXEL_CONST:
		case MTL_ARG_MATERIAL_PIXEL_SAMPLER:
			source.kind = RegisterSource::MATERIAL;
			source.index = argument.u.nameHash;
			break;
		case MTL_ARG_LITERAL_VERTEX_CONST:
		case MTL_ARG_LITERAL_PIXEL_CONST:
			if ( argument.u.literalConst )
			{
				source.kind = RegisterSource::LITERAL;
				std::copy_n( argument.u.literalConst, 4, source.literal.begin() );
			}
			break;
		case MTL_ARG_CODE_PIXEL_SAMPLER:
			source.kind = RegisterSource::ENGINE;
			source.index = argument.u.codeSampler;
			break;
		default:
			source.kind = RegisterSource::ENGINE;
			source.index = argument.u.codeConst.index;
			source.row = argument.u.codeConst.firstRow + reg - argument.dest;
			break;
		}
		return source;
	}

	// the engine sampler that the linker takes for a parameter without a line in the technique file
	RegisterSource DefaultSamplerSource( std::string_view parameter )
	{
		RegisterSource source;
		for ( const EngineValue &value : ENGINE_SAMPLERS )
		{
			if ( value.parameter && parameter == value.parameter )
			{
				source.kind = RegisterSource::ENGINE;
				return source;
			}
			++source.index;
		}
		return {};
	}

	enum RegisterFile { VERTEX_CONSTANTS, PIXEL_CONSTANTS, SAMPLERS };

	RegisterFile RegisterFileOfArgument( uint32_t type )
	{
		switch ( type )
		{
		case MTL_ARG_MATERIAL_VERTEX_CONST:
		case MTL_ARG_LITERAL_VERTEX_CONST:
		case MTL_ARG_CODE_VERTEX_CONST:
			return VERTEX_CONSTANTS;
		case MTL_ARG_MATERIAL_PIXEL_SAMPLER:
		case MTL_ARG_CODE_PIXEL_SAMPLER:
			return SAMPLERS;
		}
		return PIXEL_CONSTANTS;
	}

	RegisterSource StoredSource( const MaterialPass &pass, RegisterFile file, uint32_t reg )
	{
		const uint32_t count = pass.perPrimArgCount + pass.perObjArgCount + pass.stableArgCount;
		for ( uint32_t i = 0; i < count; ++i )
		{
			const MaterialShaderArgument &argument = pass.args[i];
			const bool isEngineConstant = argument.type == MTL_ARG_CODE_VERTEX_CONST || argument.type == MTL_ARG_CODE_PIXEL_CONST;
			const uint32_t registers = isEngineConstant ? argument.u.codeConst.rowCount : 1;
			if ( RegisterFileOfArgument( argument.type ) == file && reg >= argument.dest && reg < argument.dest + registers )
				return SourceOfArgument( argument, reg );
		}

		// Three samplers have fixed registers and only a flag in the pass
		constexpr const char *FLAG_SAMPLERS[] = { "reflectionProbeSampler", "lightmapSamplerPrimary", "lightmapSamplerSecondary" };
		if ( file == SAMPLERS && reg >= 1 && reg <= std::size( FLAG_SAMPLERS ) && pass.customSamplerFlags & 1 << ( reg - 1 ) )
			return DefaultSamplerSource( FLAG_SAMPLERS[reg - 1] );
		return {};
	}

	RegisterSource DefaultConstantSource( const ShaderUniform &uniform, uint32_t row )
	{
		RegisterSource source;
		source.kind = RegisterSource::ENGINE;
		for ( const EngineValue &value : ENGINE_CONSTANTS )
		{
			if ( uniform.name == value.parameter && row < value.count )
			{
				source.index += row;
				return source;
			}
			source.index += value.count;
		}
		for ( uint32_t matrix = 0; matrix < MATRIX_COUNT; ++matrix )
		{
			if ( uniform.name == MatrixName( matrix ) && row < MATRIX_ROWS )
			{
				source.index = FIRST_MATRIX + ( uniform.isTransposed ? matrix ^ MATRIX_FORM_TRANSPOSED : matrix );
				source.row = row;
				return source;
			}
		}
		source = {};
#ifdef GAME_COD5
		// An unknown parameter with such a name is zero
		if ( uniform.name.starts_with( "__" ) )
			source.kind = RegisterSource::LITERAL;
#endif
		return source;
	}

	RegisterSource DefaultSource( const ShaderUniform &uniform, uint32_t row )
	{
		if ( !uniform.isSampler )
			return DefaultConstantSource( uniform, row );
		return row == 0 ? DefaultSamplerSource( uniform.name ) : RegisterSource();
	}

	// The text of the engine value in a technique file; empty when it has none. The value has to fill all registers of the parameter.
	std::string EngineSourceText( const ShaderUniform &uniform, const std::vector< RegisterSource > &sources )
	{
		const RegisterSource &first = sources[0];
		for ( uint32_t row = 1; row < sources.size(); ++row )
		{
			const bool isMatrix = !uniform.isSampler && first.index >= FIRST_MATRIX;
			if ( sources[row].kind != RegisterSource::ENGINE || sources[row].index != first.index + ( isMatrix ? 0 : row ) || sources[row].row != ( isMatrix ? row : 0 ) )
				return {};
		}
		if ( first.row != 0 )
			return {};

		if ( uniform.isSampler )
		{
			const bool isNamed = first.index < std::size( ENGINE_SAMPLERS ) && ENGINE_SAMPLERS[first.index].source && sources.size() == 1;
			return isNamed ? std::string( "sampler." ) + ENGINE_SAMPLERS[first.index].source : std::string();
		}
		uint32_t index = 0;
		for ( const EngineValue &value : ENGINE_CONSTANTS )
		{
			if ( index == first.index && value.source && sources.size() <= value.count )
				return std::string( "constant." ) + value.source;
			index += value.count;
		}
		const uint32_t matrix = first.index - FIRST_MATRIX;
		if ( first.index >= FIRST_MATRIX && matrix < MATRIX_COUNT )
			return "constant." + MatrixName( uniform.isTransposed ? matrix ^ MATRIX_FORM_TRANSPOSED : matrix );
		return {};
	}

	std::string LiteralText( const std::array< float, 4 > &literal )
	{
		std::string text;
		for ( float value : literal )
			text += ( text.empty() ? "" : ", " ) + dump_text::FormatFloat( value );
		return "float4( " + text + " )";
	}
}

void ExplicitShaderArguments( const MaterialPass &pass, const ShaderCode &code, const MaterialParameterNamer &materialName,
	std::vector< ShaderArgumentLine > &lines, std::vector< std::string > &problems )
{
	for ( const ShaderUniform &uniform : code.uniforms )
	{
		const RegisterFile file = uniform.isSampler ? SAMPLERS : code.isPixelShader ? PIXEL_CONSTANTS : VERTEX_CONSTANTS;
		std::vector< RegisterSource > sources;
		bool isDefault = true;
		for ( uint32_t row = 0; row < uniform.registerCount; ++row )
		{
			sources.push_back( StoredSource( pass, file, uniform.firstRegister + row ) );
			isDefault = isDefault && sources[row] == DefaultSource( uniform, row );
		}
		// The original files always have the line for shadowCookieSampler
		if ( sources.empty() || ( isDefault && uniform.name != "shadowCookieSampler" ) )
			continue;

		std::string text;
		if ( sources[0].kind == RegisterSource::ENGINE )
			text = EngineSourceText( uniform, sources );
		else if ( sources[0].kind == RegisterSource::MATERIAL && sources.size() == 1 )
			text = "material." + materialName( sources[0].index, uniform.name );
		else if ( sources[0].kind == RegisterSource::LITERAL && sources.size() == 1 )
			text = LiteralText( sources[0].literal );

		if ( text.empty() )
			problems.push_back( uniform.name );
		else
			lines.push_back( { uniform.name, text } );
	}
}

#ifdef GAME_COD5

namespace
{
	struct WordArguments
	{
		std::string_view word;				// in the name of the technique
		std::vector< ShaderArgumentLine > lines;
	};

	const std::vector< WordArguments > WORD_ARGUMENTS =
	{
		{ "clothcharr", { { "clothcharrNormalMap_Sampler", "material.clothcharrNormalMap" } } },
		{ "specdtl", { { "specDetailMapSampler", "material.specularDetailMap" }, { "specDetailScale", "material.specDetailScale" } } },
		{ "eyeball1", { { "eyeballGlossScale", "material.eyeballGlossScale" }, { "eyeballEyeScale", "material.eyeballEyeScale" },
			{ "eyeballEyeCenter", "material.eyeballEyeCenter" }, { "eyeballGlossMap_Sampler", "material.eyeballGlossMap" } } },
		{ "clothwet1", { { "cwEnvMapParms", "material.cwEnvMapParms" }, { "cwWaterLevelHeight", "material.cwWaterLevelHeight" }, { "cwWetCosineMap_Sampler", "material.cwWetCosineMap" },
			{ "cwWetSpecularity", "material.cwWetSpecularity" }, { "cwWetnessInvert", "material.cwWetnessInvert" } } },
	};

	void AddMissing( const ShaderArgumentLine &line, std::vector< ShaderArgumentLine > &lines )
	{
		if ( std::none_of( lines.begin(), lines.end(), [&]( const ShaderArgumentLine &other ) { return other.parameter == line.parameter; } ) )
			lines.push_back( line );
	}
}

void AddUnusedShaderArguments( std::string_view technique, std::vector< ShaderArgumentLine > &lines )
{
	const std::string_view kind = technique.substr( 0, technique.find( '_' ) );
	if ( kind != "l" && kind != "lm" && kind != "lp" && kind != "lprobe" && kind != "sunpre" )
		return;

	for ( std::string_view layer : TextureLayers( technique ) )
	{
		const size_t detail = layer.find( 'd' );
		if ( detail == std::string_view::npos )
			continue;
		const std::string number( layer[detail + 1] == '0' ? "" : layer.substr( detail + 1, 1 ) );
		AddMissing( { "detailMapSampler" + number, "material.detailMap" + number }, lines );
		AddMissing( { "detailScale" + number, "material.detailScale" + number }, lines );
	}
	const std::string words = std::string( technique ) + "_";
	for ( const WordArguments &entry : WORD_ARGUMENTS )
	{
		const bool isInName = words.find( "_" + std::string( entry.word ) + "_" ) != std::string::npos;
		// the older techniques for one light do not know the specular detail map
		if ( !isInName || ( kind == "l" && entry.word == "specdtl" ) )
			continue;
		for ( const ShaderArgumentLine &line : entry.lines )
			AddMissing( line, lines );
	}
}

#endif

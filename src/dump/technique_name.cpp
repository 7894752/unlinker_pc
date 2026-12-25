/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "technique_name.h"

#include <algorithm>

namespace
{
	bool IsLayerNumber( char c )
	{
		return c >= '0' && c <= '4';
	}

	struct TechniqueVersions
	{
		std::string_view technique;		// first words of the name; the whole name when it ends in '$'
		const char *vertexShader;
		const char *pixelShader;
	};

	// the first entry that fits counts, all other techniques have 2.0
	constexpr TechniqueVersions TECHNIQUE_VERSIONS[] =
	{
		{ "lm", "3.0", "3.0" },
		{ "lp", "3.0", "3.0" },
		{ "lprobe", "3.0", "3.0" },
		{ "cooktorrance", "3.0", "3.0" },
		{ "poison", "3.0", "3.0" },
		{ "water_dynamic_editor", "1.1", "1.1" },
		{ "water_dynamic", "3.0", "3.0" },
		{ "water_cutaway", "2.0", "1.1" },
		{ "flamethrowerfx", "1.1", "3.0" },

		{ "build_floatz_clear", "1.1", "2.0" },
		{ "build_shadowmap_depth_test", "2.0", "2.0" },
		{ "build_shadowmap_depth", "1.1", "1.1" },
		{ "build_shadowmap_model_test", "2.0", "2.0" },
		{ "build_shadowmap_model", "1.1", "1.1" },
		{ "zprepass_treecanopy", "2.0", "2.0" },
		{ "zprepass", "1.1", "1.1" },
		{ "fakelight", "1.1", "1.1" },
		{ "wireframe_solid_flag", "2.0", "1.1" },
		{ "wireframe_solid", "1.1", "1.1" },

		{ "vertcol_mul", "1.1", "1.1" },
		{ "vertcol", "1.1", "2.0" },
		{ "vcsh", "1.1", "2.0" },
		{ "vcsh0", "1.1", "2.0" },
		{ "effect", "1.1", "2.0" },
		{ "sky", "1.1", "2.0" },
		{ "case", "1.1", "2.0" },
		{ "cinematic", "1.1", "2.0" },
		{ "textured", "1.1", "1.1" },
		{ "reflexsight", "1.1", "2.0" },
		{ "shadowcookie_display", "1.1", "2.0" },
		{ "shadowoverlay", "1.1", "2.0" },
		{ "particle_cloud$", "1.1", "1.1" },
		{ "particle_cloud_add$", "1.1", "1.1" },
		{ "particle_blend", "1.1", "2.0" },
		{ "particle_zdownsample", "1.1", "2.0" },

		{ "motionblurframebased", "1.1", "2.0" },
		{ "motionblurradial", "1.1", "2.0" },
		{ "revivefx", "1.1", "2.0" },
		{ "postfx", "1.1", "2.0" },
		{ "dof", "1.1", "2.0" },
		{ "small", "1.1", "2.0" },
		{ "passthru_film", "1.1", "2.0" },
		{ "passthru", "1.1", "1.1" },
		{ "clear", "1.1", "1.1" },
		{ "pixel_cost_add", "1.1", "1.1" },
		{ "stencildisplay", "1.1", "1.1" },
		{ "stencilshadow", "1.1", "1.1" },
	};

	// true when name consists of the words or has more words behind them
	bool StartsWithWords( std::string_view name, std::string_view words )
	{
		return name.starts_with( words ) && ( name.size() == words.size() || name[words.size()] == '_' );
	}
}

std::vector< std::string_view > TextureLayers( std::string_view name )
{
	std::vector< std::string_view > layers;
	for ( size_t pos = 0; pos + 4 <= name.size(); )
	{
		const bool isLayer = std::string_view( "abrtm" ).find( name[pos] ) != std::string_view::npos && IsLayerNumber( name[pos + 1] ) && name[pos + 2] == 'c'
			&& IsLayerNumber( name[pos + 3] );
		if ( !isLayer )
		{
			++pos;
			continue;
		}
		size_t end = pos + 4;
		for ( char map : { 'd', 'n', 's' } )
		{
			if ( end + 2 <= name.size() && name[end] == map && IsLayerNumber( name[end + 1] ) )
				end += 2;
		}
		layers.push_back( name.substr( pos, end - pos ) );
		pos = end;
	}
	return layers;
}

std::string_view BehindLayer( std::string_view name, std::string_view layer )
{
	return name.substr( layer.data() + layer.size() - name.data() );
}

std::string_view GeometryPrefix( std::string_view techSet )
{
	for ( std::string_view prefix : { "mc_", "wc_", "m_", "w_" } )
	{
		if ( techSet.starts_with( prefix ) )
			return prefix;
	}
	return {};
}

std::string_view BaseTechniqueSetName( std::string_view techSet )
{
	if ( techSet.starts_with( "sm2/" ) )
		techSet.remove_prefix( 4 );
	techSet.remove_prefix( GeometryPrefix( techSet ).size() );
	return techSet;
}

bool IsTechniqueSetKind( std::string_view baseName, std::string_view kind )
{
	return StartsWithWords( baseName, kind );
}

std::string UsualLitShader( std::string_view techSet )
{
	const std::string_view name = BaseTechniqueSetName( techSet );
	if ( IsTechniqueSetKind( name, "unlit_multiply" ) )
		return "mul.hlsl";
	const std::vector< std::string_view > layers = TextureLayers( name );
	if ( !name.starts_with( "l_sm_" ) || layers.size() != 1 )
		return {};
	const std::string_view kind = GeometryPrefix( techSet ).starts_with( 'm' ) ? "lp_" : "lm_";
	return std::string( kind ).append( layers[0] ).append( "_sm3" ).append( BehindLayer( name, layers[0] ) ).append( ".hlsl" );
}

std::string UsualShaderVersion( std::string_view technique, bool isPixelShader )
{
	const auto found = std::find_if( std::begin( TECHNIQUE_VERSIONS ), std::end( TECHNIQUE_VERSIONS ), [&]( const TechniqueVersions &entry ) {
		return entry.technique.ends_with( '$' ) ? technique == entry.technique.substr( 0, entry.technique.size() - 1 ) : StartsWithWords( technique, entry.technique ); } );
	if ( found == std::end( TECHNIQUE_VERSIONS ) )
		return "2.0";
	const std::string version = isPixelShader ? found->pixelShader : found->vertexShader;
	return version == "3.0" && Contains( technique, "_sm2" ) ? "2.0" : version;
}

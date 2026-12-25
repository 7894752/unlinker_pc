/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "binary_util.h"
#include "material_zone.h"
#include "shader_files.h"
#include "technique_name.h"
#include "technique_text.h"
#include "techset_text.h"
#include "core/dump.h"
#include "core/text.h"

#include <algorithm>

namespace
{
	/*
	The version of a shader in the technique file. For shader model 3 the linker always takes 3.0. For shader model 2 it is the one of the
	program, but the linker loads a shader only once, with the version of the first technique that uses it, and for these shaders some of the
	original techniques name 1.1 and others 2.0.
	*/
	std::string ShaderVersion( std::string_view technique, const ShaderProgram &shader, const ShaderCode &code )
	{
		const bool hasTwoVersions = shader.name.starts_with( "vertcol_simple" ) || shader.name.starts_with( "vertcol_shaded" );
		return code.versionMajor >= 3 || hasTwoVersions ? UsualShaderVersion( technique, code.isPixelShader ) : code.Version();
	}

	// The techniques for both shader models come from the same text, which has a line when one of the shaders needs it.
	TechniqueShader RestoreShader( const MaterialTechnique &technique, unsigned int passIndex, bool isPixelShader, MaterialZone &zone, DumpContext &context )
	{
		const std::string place = "technique " + std::string( technique.name );
		const auto materialName = [&]( uint32_t nameHash, std::string_view parameter ) {
			const std::string &name = zone.Names().Find( nameHash, {}, {} );
			if ( !zone.Names().IsKnown( nameHash ) )
				context.Loss( place, "the fastfile has only a number for the material value of " + std::string( parameter ) + ", '" + name + "' is a made-up name with the same number" );
			return name;
		};

		TechniqueShader shader;
		const TechniqueVariants &variants = zone.VariantsOfTechnique( &technique );
		for ( const ShaderModel model : { SHADER_MODEL_3, SHADER_MODEL_2 } )
		{
			if ( !variants[model] || passIndex >= variants[model]->passCount )
				continue;
			const MaterialPass &pass = variants[model]->passArray[passIndex];
			const ShaderProgram program = isPixelShader ? PixelShaderOf( pass ) : VertexShaderOf( pass );
			ShaderCode code;
			if ( !ReadShaderCode( program, code ) )
			{
				context.Loss( place, std::string( isPixelShader ? "the pixel" : "the vertex" ) + " shader of the fastfile is damaged or has no list of its parameters" );
				continue;
			}
			std::vector< ShaderArgumentLine > lines;
			std::vector< std::string > problems;
			ExplicitShaderArguments( pass, code, materialName, lines, problems );
			for ( const std::string &parameter : problems )
				context.Loss( place, "a technique file cannot say what the fastfile has for the shader parameter " + parameter );

			shader.name = program.name;
			shader.version = ShaderVersion( technique.name, program, code );
			for ( const ShaderArgumentLine &line : lines )
			{
				const auto isSame = [&]( const ShaderArgumentLine &other ) { return other.parameter == line.parameter; };
				if ( std::none_of( shader.arguments.begin(), shader.arguments.end(), isSame ) )
					shader.arguments.push_back( line );
			}
		}
#ifdef GAME_COD5
		if ( isPixelShader )
			AddUnusedShaderArguments( technique.name, shader.arguments );
#endif
		return shader;
	}

	std::vector< TechniqueStream > RestoreStreams( const MaterialTechnique &technique, const MaterialPass &pass, DumpContext &context )
	{
		std::vector< TechniqueStream > streams;
		if ( !pass.vertexDecl )
			return streams;
		const size_t count = std::min< size_t >( pass.vertexDecl->streamCount, std::size( pass.vertexDecl->routing.data ) );
		for ( size_t i = 0; i < count; ++i )
		{
			const MaterialStreamRouting &stream = pass.vertexDecl->routing.data[i];
			if ( StreamSourceName( stream.source ) && StreamDestinationName( stream.dest ) )
				streams.push_back( { stream.source, stream.dest } );
			else
				context.Loss( "technique " + std::string( technique.name ), "the fastfile has an unknown kind of vertex data" );
		}
		return streams;
	}

	bool WriteTechnique( const MaterialTechnique &technique, MaterialZone &zone, DumpContext &context )
	{
		std::vector< TechniquePass > passes;
		for ( unsigned int i = 0; i < technique.passCount; ++i )
		{
			const StateMap &stateMap = zone.StateMapOfPass( technique.name, i );
			if ( zone.IsFirstUse( "statemaps/" + stateMap.name ) && !context.WriteText( "statemaps/" + stateMap.name + ".sm", StateMapText( stateMap ) ) )
				return false;
			passes.push_back( { stateMap.name, RestoreShader( technique, i, false, zone, context ), RestoreShader( technique, i, true, zone, context ),
				RestoreStreams( technique, technique.passArray[i], context ) } );
		}
		return context.WriteText( "techniques/" + std::string( technique.name ) + ".tech", TechniqueText( technique.name, passes ) );
	}
}

DUMP_ASSET( ASSET_TYPE_TECHNIQUE_SET, MaterialTechniqueSet )
{
	const std::string_view name = WithoutStubMark( asset->name );
	MaterialZone &zone = ZoneMaterials( context );
	TechniquesByType techniques;
	for ( int type = 0; type < TECHNIQUE_COUNT; ++type )
	{
		const MaterialTechnique *technique = asset->techniques[type];
		if ( !technique || !technique->name )
			continue;
		techniques.emplace( TechniqueTypeName( type ), technique->name );
		if ( zone.IsFirstUse( "techniques/" + std::string( technique->name ) ) && !WriteTechnique( *technique, zone, context ) )
			return false;
	}
	RestoreEditorTechniques( name, techniques );

	// The linker loads this one together with the set for shader model 3
	if ( name.starts_with( "sm2/" ) )
		context.SuppressDefaultCsv();
	return context.WriteText( "techsets/" + std::string( name ) + ".techset", TechniqueSetText( name, techniques ) );
}

DUMP_FLUSH( ASSET_TYPE_TECHNIQUE_SET, Shaders )
{
	ShaderFiles files;
	const auto addShader = [&]( const MaterialTechnique &technique, const ShaderProgram &shader ) {
		ShaderCode code;
		// the file needs nothing but the version, so a shader without a list of its parameters is fine here
		if ( ReadShaderCode( shader, code ) || code.versionMajor )
			files.Add( shader, code, ShaderVersion( technique.name, shader, code ) );
	};
	for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_TECHNIQUE_SET ); ++i )
	{
		const auto *techSet = static_cast< const MaterialTechniqueSet * >( context.AssetAt( ASSET_TYPE_TECHNIQUE_SET, i ) );
		for ( const MaterialTechnique *technique : techSet->techniques )
		{
			for ( unsigned int pass = 0; technique && technique->name && pass < technique->passCount; ++pass )
			{
				addShader( *technique, VertexShaderOf( technique->passArray[pass] ) );
				addShader( *technique, PixelShaderOf( technique->passArray[pass] ) );
			}
		}
	}
	return files.Write( context );
}

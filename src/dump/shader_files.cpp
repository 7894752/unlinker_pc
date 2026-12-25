/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "shader_files.h"
#include "binary_util.h"
#include "core/dump.h"
#ifdef GAME_COD4
#include "core/hash.h"
#endif

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace
{
	void AppendWord( std::string &data, uint32_t value )
	{
		data.append( reinterpret_cast< const char * >( &value ), sizeof( value ) );
	}

	std::string FileVersion( std::string version )
	{
		std::replace( version.begin(), version.end(), '.', '_' );
		return version;
	}

	std::string FileContent( const ShaderProgram &shader )
	{
		const uint32_t size = shader.tokenCount * sizeof( uint32_t );
		std::string content;
		AppendWord( content, size );
		return content.append( reinterpret_cast< const char * >( shader.tokens ), size );
	}
}

void ShaderFiles::Add( const ShaderProgram &shader, const ShaderCode &code, const std::string &textVersion )
{
	const std::string name( shader.name );
	m_files.emplace( File{ false, code.isPixelShader, name, FileVersion( code.Version() ) }, shader );
	// for shader model 3 the version in the text does not matter
	if ( code.versionMajor < 3 && code.Version() != textVersion )
		m_files.emplace( File{ true, code.isPixelShader, name, FileVersion( textVersion ) }, shader );
}

#ifdef GAME_COD4

/*
In the mod tools a file has the checksum of the source text of its shader in the name, and shader_bin/shader_names says which checksum belongs
to which shader. The source text is not in a fastfile, so a checksum of the program takes its place.
*/
namespace
{
	using Checksums = std::map< uint32_t, uint32_t >;	// by the hash of the shader name, in order because the linker searches in halves

	uint32_t ReadWord( std::string_view &data )
	{
		uint32_t value = 0;
		if ( data.size() < sizeof( value ) )
			data = {};
		else
		{
			std::memcpy( &value, data.data(), sizeof( value ) );
			data.remove_prefix( sizeof( value ) );
		}
		return value;
	}

	Checksums ReadChecksums( std::string_view &data )
	{
		Checksums checksums;
		for ( uint32_t count = ReadWord( data ); count > 0 && !data.empty(); --count )
		{
			const uint32_t name = ReadWord( data );
			checksums[name] = ReadWord( data );
		}
		return checksums;
	}

	void AppendChecksums( std::string &data, const Checksums &checksums )
	{
		AppendWord( data, static_cast< uint32_t >( checksums.size() ) );
		for ( const auto &[name, checksum] : checksums )
		{
			AppendWord( data, name );
			AppendWord( data, checksum );
		}
	}

	// With the name in it, two shaders never share a file, so that one can be replaced alone. 0 would mean that there is no such shader.
	uint32_t Checksum( const ShaderProgram &shader )
	{
		const uint64_t hash = HashBytes( shader.tokens, shader.tokenCount * sizeof( uint32_t ), HashBytes( shader.name.data(), shader.name.size() ) );
		return static_cast< uint32_t >( hash ) | 1;
	}
}

#endif

bool ShaderFiles::Write( DumpContext &context ) const
{
#ifdef GAME_COD4
	Checksums ownChecksums[2];		// vertex shaders, pixel shaders
	for ( const auto &[file, shader] : m_files )
	{
		// the programs for both shader models have the same checksum, the last one is for shader model 3
		if ( !file.isCopy )
			ownChecksums[file.isPixelShader][HashAssetName( file.shader )] = Checksum( shader );
	}
	// Other fastfiles may have filled the list before. Their entries stay, there can be only one version of a shader.
	Checksums checksums[2];
	const auto addChecksums = [&]( std::string_view present ) {
		std::string file;
		for ( int type = 0; type < 2; ++type )
		{
			checksums[type] = ReadChecksums( present );
			checksums[type].insert( ownChecksums[type].begin(), ownChecksums[type].end() );
			AppendChecksums( file, checksums[type] );
		}
		return file;
	};
	if ( !context.UpdateData( "shader_bin/shader_names", addChecksums ) )
		return false;
#endif

	for ( const auto &[file, shader] : m_files )
	{
		const std::string target = ( file.isPixelShader ? "ps_" : "vs_" ) + file.version;
#ifdef GAME_COD4
		const uint32_t hash = checksums[file.isPixelShader].at( HashAssetName( file.shader ) );
#else
		const uint32_t hash = HashAssetName( target + "_" + file.shader );
#endif
		char path[64];
		std::snprintf( path, sizeof( path ), "shader_bin/%s_%08x", target.c_str(), hash );
		const std::string content = FileContent( shader );
		const auto keepPresent = [&]( std::string_view present ) { return present.empty() ? content : std::string( present ); };
		if ( file.isCopy ? !context.UpdateData( path, keepPresent ) : !context.WriteData( path, content.data(), content.size() ) )
			return false;
	}
	return true;
}

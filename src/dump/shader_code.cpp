/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "shader_code.h"
#include "engine.h"

#include <cstring>

namespace
{
	constexpr uint32_t OPCODE_COMMENT = 0xFFFE;
	constexpr uint32_t VERSION_VERTEX_SHADER = 0xFFFE;
	constexpr uint32_t VERSION_PIXEL_SHADER = 0xFFFF;
	constexpr uint32_t CONSTANT_TABLE_TAG = 'C' | 'T' << 8 | 'A' << 16 | 'B' << 24;
	constexpr uint32_t MAX_REGISTERS = 256;		// float registers of vertex shader 3.0

	// the structures of d3dx9shader.h
	struct ConstantTable
	{
		uint32_t size;
		uint32_t creator;
		uint32_t version;
		uint32_t constantCount;
		uint32_t constants;
		uint32_t flags;
		uint32_t target;
	};

	struct ConstantInfo
	{
		uint32_t name;
		uint16_t registerSet;
		uint16_t registerIndex;
		uint16_t registerCount;
		uint16_t reserved;
		uint32_t typeInfo;
		uint32_t defaultValue;
	};

	struct TypeInfo
	{
		uint16_t parameterClass;
		uint16_t type;
		uint16_t rows;
		uint16_t columns;
		uint16_t elements;
		uint16_t structMembers;
		uint32_t structMemberInfo;
	};

	constexpr uint16_t REGISTER_SET_SAMPLER = 3;
	constexpr uint16_t CLASS_MATRIX_COLUMNS = 3;

	template< class T >
	bool Read( std::string_view data, uint64_t offset, T &value )
	{
		if ( offset + sizeof( T ) > data.size() )
			return false;
		std::memcpy( &value, data.data() + offset, sizeof( T ) );
		return true;
	}

	bool ReadUniform( std::string_view table, const ConstantInfo &info, ShaderUniform &uniform )
	{
		TypeInfo type;
		if ( !Read( table, info.typeInfo, type ) || info.name >= table.size() )
			return false;
		const std::string_view name = table.substr( info.name );
		const size_t length = name.find( '\0' );
		if ( length == 0 || length == std::string_view::npos || info.registerIndex + info.registerCount > MAX_REGISTERS )
			return false;
		uniform.name = name.substr( 0, length );
		uniform.isSampler = info.registerSet == REGISTER_SET_SAMPLER;
		uniform.isTransposed = type.parameterClass == CLASS_MATRIX_COLUMNS;
		uniform.firstRegister = info.registerIndex;
		uniform.registerCount = info.registerCount;
		return true;
	}

	bool ReadConstantTable( std::string_view table, std::vector< ShaderUniform > &uniforms )
	{
		ConstantTable header;
		if ( !Read( table, 0, header ) )
			return false;
		for ( uint32_t i = 0; i < header.constantCount; ++i )
		{
			ConstantInfo info;
			ShaderUniform uniform;
			if ( !Read( table, header.constants + uint64_t{ i } * sizeof( ConstantInfo ), info ) || !ReadUniform( table, info, uniform ) )
				return false;
			uniforms.push_back( uniform );
		}
		return true;
	}
}

ShaderProgram VertexShaderOf( const MaterialPass &pass )
{
	const MaterialVertexShader *shader = pass.vertexShader;
	if ( !shader || !shader->name )
		return {};
	return { shader->name, shader->prog.loadDef.program, shader->prog.loadDef.programSize };
}

ShaderProgram PixelShaderOf( const MaterialPass &pass )
{
	const MaterialPixelShader *shader = pass.pixelShader;
	if ( !shader || !shader->name )
		return {};
	return { shader->name, shader->prog.loadDef.program, shader->prog.loadDef.programSize };
}

bool ReadShaderCode( const ShaderProgram &program, ShaderCode &code )
{
	code = {};
	const uint32_t *tokens = program.tokens;
	if ( !program.tokenCount || ( tokens[0] >> 16 != VERSION_VERTEX_SHADER && tokens[0] >> 16 != VERSION_PIXEL_SHADER ) )
		return false;
	code.isPixelShader = tokens[0] >> 16 == VERSION_PIXEL_SHADER;
	code.versionMajor = tokens[0] >> 8 & 0xFF;
	code.versionMinor = tokens[0] & 0xFF;

	// The compiler writes its comments in front of the first instruction
	for ( uint32_t pos = 1; pos < program.tokenCount && ( tokens[pos] & 0xFFFF ) == OPCODE_COMMENT; )
	{
		const uint32_t length = tokens[pos] >> 16 & 0x7FFF;
		++pos;
		if ( length > program.tokenCount - pos )
			return false;
		if ( length && tokens[pos] == CONSTANT_TABLE_TAG )
			return ReadConstantTable( { reinterpret_cast< const char * >( tokens + pos + 1 ), ( length - 1 ) * sizeof( uint32_t ) }, code.uniforms );
		pos += length;
	}
	return false;
}

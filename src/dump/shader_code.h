/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef SHADER_CODE_H
#define SHADER_CODE_H

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

struct MaterialPass;

// a compiled shader of a fastfile
struct ShaderProgram
{
	std::string_view name;
	const uint32_t *tokens = nullptr;
	uint32_t tokenCount = 0;
};

ShaderProgram VertexShaderOf( const MaterialPass &pass );
ShaderProgram PixelShaderOf( const MaterialPass &pass );

// a parameter of a shader, from the constant table that the compiler leaves in the bytecode
struct ShaderUniform
{
	std::string name;
	bool isSampler;
	bool isTransposed;				// the registers hold the columns of the matrix
	uint32_t firstRegister;
	uint32_t registerCount;
};

struct ShaderCode
{
	bool isPixelShader = false;
	uint32_t versionMajor = 0;
	uint32_t versionMinor = 0;
	std::vector< ShaderUniform > uniforms;

	std::string Version() const { return std::to_string( versionMajor ) + "." + std::to_string( versionMinor ); }
};

// False when the program is no shader or its constant table is missing or damaged. In the second case code has the version.
bool ReadShaderCode( const ShaderProgram &program, ShaderCode &code );

#endif

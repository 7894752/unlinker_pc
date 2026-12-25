/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef SHADER_FILES_H
#define SHADER_FILES_H

#include "shader_code.h"

#include <compare>
#include <map>

class DumpContext;

// The files of raw/shader_bin. The linker cannot compile shaders, it takes the compiled programs from there.
class ShaderFiles
{
public:
	// textVersion: the one in the technique file. The linker looks for a file with this version when no other technique has loaded the shader.
	void Add( const ShaderProgram &shader, const ShaderCode &code, const std::string &textVersion );
	bool Write( DumpContext &context ) const;

private:
	struct File
	{
		bool isCopy;			// the program has another version than the name of the file; the others come first
		bool isPixelShader;
		std::string shader;
		std::string version;	// for example "3_0"

		auto operator<=>( const File &other ) const = default;
	};

	std::map< File, ShaderProgram > m_files;
};

#endif

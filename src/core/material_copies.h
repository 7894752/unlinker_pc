/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_COPIES_H
#define MATERIAL_COPIES_H

#include "loaded_zone.h"

#include <string>
#include <string_view>
#include <unordered_map>

/*
linker_pc takes the name of a material from the inside of its file and never compares it with the name of the file. When somebody copied a
material file and left the old name in it, the fastfile has different materials with the same name. The materials of the second file get a
name of their own here ("mc/mtl_lens_copy2"), so everything that uses them names the right file. The file has to keep the old name inside.
*/
class MaterialCopies
{
public:
	// renames the copies in the zone
	explicit MaterialCopies( const LoadedZone &zone );

	std::string_view NameInFile( const Material &material ) const;

private:
	struct Copy
	{
		std::string name;
		std::string nameInFile;
	};
	std::unordered_map< const Material *, Copy > m_copies;
};

#endif

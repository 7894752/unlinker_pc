/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef LINKER_LOG_H
#define LINKER_LOG_H

#include "asset_index.h"

#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

/*
The errors of linker_pc, which it saves in the fastfile. They name the files that were missing when the fastfile was made; nothing else in it
shows that.
*/
class LinkerLog
{
public:
	// an asset that the zone source names, but the linker could not load
	struct FailedAsset
	{
		AssetName asset;
		std::string nextMissingFile;	// the sound file that the linker missed next
	};

	explicit LinkerLog( const LoadedZone &zone );

	std::string_view Text() const { return m_text; }

	// true for a raw file that the linker did not find
	bool IsMissingFile( std::string_view path ) const;

	const std::vector< FailedAsset > &FailedAssets() const { return m_failedAssets; }

	// True for a model whose raw file names no physics preset, although an effect lets it fall. The linker gives it the default one
	bool HadNoPhysicsPreset( std::string_view model ) const;

	// the same for a dynamic entity at this place
	bool HadNoPhysicsPreset( const float origin[3] ) const;

	// names of color corrections that the linker did not know, one for every reflection probe that asked for one
	const std::vector< std::string > &UnknownColorCorrections() const { return m_unknownColorCorrections; }

private:
	void AddFailedAsset( std::string_view type, std::string_view name );

	std::string_view m_text;
	std::set< std::string > m_missingFiles;
	std::set< std::string > m_modelsWithoutPhysics;
	std::set< std::string, std::less<> > m_entitiesWithoutPhysics;		// their places as the messages have them
	std::vector< FailedAsset > m_failedAssets;
	std::vector< std::string > m_unknownColorCorrections;
};

#endif

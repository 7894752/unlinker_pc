/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_CONTEXT_H
#define DUMP_CONTEXT_H

#include "dump.h"
#include "effect_order.h"
#include "linker_log.h"
#include "lost_names.h"
#include "material_copies.h"
#include "output_folder.h"
#include "zone_list.h"

#include <array>
#include <set>
#include <string>
#include <string_view>
#include <vector>

struct DumpOptions
{
	std::array< bool, ASSET_TYPE_COUNT > types;
	bool allTypes = true;		// false: only some types, which is not enough for a zone list
	bool placeholders = false;
	bool exact = false;
};

struct DumpStats
{
	size_t assetsDumped = 0;
	size_t assetsFailed = 0;
	size_t losses = 0;
};

class ZoneDumpContext final : public DumpContext
{
public:
	ZoneDumpContext( const LoadedZone &zone, OutputFolder &out, const DumpOptions &options );

	const char *ZoneName() const override;
	bool WriteText( std::string_view path, std::string_view text ) override;
	bool WriteData( std::string_view path, const void *data, size_t size ) override;
	bool UpdateData( std::string_view path, const std::function< std::string( std::string_view present ) > &update ) override;
	bool WritePlaceholder( std::string_view path, const void *data, size_t size ) override;
	bool AddArchiveFile( std::string_view path, const void *placeholder, size_t size ) override;
	const char *ScriptString( unsigned int index ) const override;
	int ScriptStringCount() const override;
	void Loss( std::string_view field, std::string_view reason ) override;
	void AddZoneCsv( std::string_view type, std::string_view arg ) override;
	void AddZoneCsvAt( int place, std::string_view type, std::string_view arg ) override;
	int AssetPlace() const override;
	void AddFailedLines( int place, std::string_view missingFile ) override;
	void SuppressDefaultCsv() override;
	const void *FindAsset( int assetType, std::string_view name ) const override;
	const void *FindFirstAsset( int assetType ) const override;
	size_t AssetCount( int assetType ) const override;
	const void *AssetAt( int assetType, size_t index ) const override;
	std::vector< std::string_view > ForeignAssets( int assetType ) const override;
	std::string ReadRawFile( std::string_view path ) const override;
	int ListPlace( int assetType, const void *asset ) const override;
	bool IsMpZone() const override;
	bool IsExact() const override { return m_options.exact; }
	std::string_view NameInMaterialFile( const Material &material ) const override;
	bool HadNoPhysicsPreset( const XModel &model ) const override;
	bool HadNoPhysicsPreset( const DynEntityDef &entity ) const override;
	std::vector< std::string > UnknownColorCorrections() const override;
	std::string WeaponFolder( const WeaponDef &weapon ) const override;
	std::vector< EffectElement > EffectElements() const override;

	// Writes all assets, the lists and the loss report; false when something could not be written
	bool Run( DumpStats &outStats );
	const IgnoreLists &Ignored() const { return m_ignoreLists; }
	size_t ArchiveFiles() const { return m_archiveFiles.size(); }

private:
	void DumpAsset( int asset, DumpStats &stats );
	void DumpGroups( DumpStats &stats );
	bool WriteCharacterList( const ZoneAsset &asset );
	bool WriteLoadScreen();
	bool IsFailedLineNeeded( const AssetName &asset ) const;
	std::vector< std::string > FailedLines() const;
	bool WriteReports() const;

	struct LossRecord
	{
		std::string assetType;
		std::string assetName;
		std::string field;
		std::string reason;
	};

	const LoadedZone &m_zone;
	OutputFolder &m_out;
	DumpOptions m_options;
	LinkerLog m_log;
	MaterialCopies m_materialCopies;	// has to be before all members that read names
	AssetIndex m_index;
	EffectOrder m_effectOrder;
	ZoneList m_list;
	IgnoreLists m_ignoreLists;
	std::vector< LoadScreenPicture > m_loadScreen;
	std::vector< Material > m_loadScreenMaterials;	// the assets of m_loadScreen under their own names
	std::array< std::vector< const void * >, ASSET_TYPE_COUNT > m_assetsOfType;
	std::array< std::unordered_map< const void *, int >, ASSET_TYPE_COUNT > m_listPlaces;

	std::string m_curType;
	std::string m_curName;
	int m_curAsset = 0;
	bool m_wantsDefaultLine = false;
	std::vector< LossRecord > m_losses;
	std::set< std::string > m_archiveFiles;
	std::set< std::string > m_failedLinesWithPlace;
};

bool DB_HasDumper( int assetType );

#endif

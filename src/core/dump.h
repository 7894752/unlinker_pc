/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_H
#define DUMP_H

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

struct DynEntityDef;
struct Material;
struct WeaponDef;
struct XModel;

// The linker loads every effect that an element names in the raw file. But it drops the name when the flag for it is missing, so only the asset
// list of the fastfile still shows this effect
struct EffectElement
{
	int index;							// in FxEffectDef::elemDefs
	std::string_view hiddenImpact;		// "fxOnImpact" without the flag "playOnTouch"
	std::string_view hiddenEmission;	// "emission" without the flag "playOnRun"
};

/*
Everything a dumper may do with the outside world. Paths are relative to the raw folder of the output, with forward slashes
("weapons/sp/colt"); a path that would leave the output folder is refused.
*/
class DumpContext
{
public:
	virtual ~DumpContext() = default;

	virtual const char *ZoneName() const = 0;

	// text is written with CRLF line ends, data as it is; both return false when the path is refused or the file cannot be written
	virtual bool WriteText( std::string_view path, std::string_view text ) = 0;
	virtual bool WriteData( std::string_view path, const void *data, size_t size ) = 0;

	// For an index that several fastfiles fill: update gets the present content of the file, empty when there is none, and returns the new
	// one. A file written with WriteText or WriteData does not replace one with other content that was there before.
	virtual bool UpdateData( std::string_view path, const std::function< std::string( std::string_view present ) > &update ) = 0;

	// For a file that the fastfile only names, but linker_pc wants to see. Writes nothing without --placeholders or when there is such a
	// file already
	virtual bool WritePlaceholder( std::string_view path, const void *data, size_t size ) = 0;

	// The same for a file that the games read from their .iwd files, for example a streamed image. It also goes into the list of these files.
	// linker_pc writes the same error again when a file is not there that was missing before, so such a file gets no placeholder
	virtual bool AddArchiveFile( std::string_view path, const void *placeholder, size_t size ) = 0;

	// text of a script string index of this zone; empty when null or out of range
	virtual const char *ScriptString( unsigned int index ) const = 0;
	virtual int ScriptStringCount() const = 0;

	// records information that the fastfile does not contain or that cannot be written exactly
	virtual void Loss( std::string_view field, std::string_view reason ) = 0;

	// emits a custom zone_source/<zone>.csv line ("type,arg") and suppresses the automatic line for the current asset
	virtual void AddZoneCsv( std::string_view type, std::string_view arg ) = 0;

	// The same for a file that stands for several assets, at the place of the first one: the order of the lines is the order of the
	// assets in the fastfile. AssetPlace gives the place of the current asset
	virtual void AddZoneCsvAt( int place, std::string_view type, std::string_view arg ) = 0;
	virtual int AssetPlace() const = 0;

	// With --exact, lines of the old zone source that failed stand in the new one, too. This puts the ones that failed right before linker_pc
	// missed a sound file at a place of the zone source.
	virtual void AddFailedLines( int place, std::string_view missingFile ) = 0;

	// suppresses the automatic zone_source/<zone>.csv line for the current asset (e.g. menu or grouped asset emitted at flush)
	virtual void SuppressDefaultCsv() = 0;

	// looks up another asset in the loaded zone (ignoring leading ',' stub prefix); returns nullptr if not present
	virtual const void *FindAsset( int assetType, std::string_view name ) const = 0;
	virtual const void *FindFirstAsset( int assetType ) const = 0;

	// enumerates non-stub assets of a given type (top-level and inline sub-assets)
	virtual size_t AssetCount( int assetType ) const = 0;
	virtual const void *AssetAt( int assetType, size_t index ) const = 0;

	// names of the assets of other fastfiles that this one refers to
	virtual std::vector< std::string_view > ForeignAssets( int assetType ) const = 0;

	// Content of a raw file that is already there, because another fastfile was unlinked into the folder before or because this is the folder
	// of a game with the mod tools. Empty when there is none
	virtual std::string ReadRawFile( std::string_view path ) const = 0;

	// The place of an asset in the asset list of the fastfile, which shows the order in which the linker loaded the assets. -1 for one that
	// is only stored inside others
	virtual int ListPlace( int assetType, const void *asset ) const = 0;

	// true when the zone targets multiplayer (has game_map_mp/col_map_mp or mp_/_mp zone name)
	virtual bool IsMpZone() const = 0;

	// true with --exact: the same fastfile after linking is more important than raw files that are easy to read
	virtual bool IsExact() const = 0;

	// The name that a material file has to contain, with the prefix of the material ("mc/"). It is not the name of the file when the zone has
	// several materials with one name
	virtual std::string_view NameInMaterialFile( const Material &material ) const = 0;

	// True for a model whose raw file names no physics preset, although an effect lets it fall. The linker gives it the default one and
	// saves an error about that
	virtual bool HadNoPhysicsPreset( const XModel &model ) const = 0;
	virtual bool HadNoPhysicsPreset( const DynEntityDef &entity ) const = 0;

	// With --exact, the names of the color corrections that linker_pc did not know, one for every reflection probe that asked for one
	virtual std::vector< std::string > UnknownColorCorrections() const = 0;

	// "mp" or "sp": the folder below raw/weapons that a weapon was loaded from
	virtual std::string WeaponFolder( const WeaponDef &weapon ) const = 0;

	// The current asset is an effect: its looping and one-shot elements in the order of the file, as far as the asset list shows it. In the
	// fastfile all looping ones come first
	virtual std::vector< EffectElement > EffectElements() const = 0;
};

// the asset stays valid until the functions of DUMP_FLUSH have run
using DumpFunction = bool ( * )( const void *asset, DumpContext &context );
using DumpFlushFunction = bool ( * )( DumpContext &context );

struct DumpRegistration
{
	DumpRegistration( int assetType, DumpFunction function );
};

struct DumpFlushRegistration
{
	DumpFlushRegistration( int assetType, DumpFlushFunction function );
};

/*
Defines and registers the dumper of one asset type. It gets every asset of the type that the fastfile contains, but not the stand-ins for
assets of other fastfiles (",name"). The impactfx and the default sound curve of Call of Duty 4 have no name.

	DUMP_ASSET( ASSET_TYPE_PHYSPRESET, PhysPreset )
	{
		return context.WriteText( ... asset->name ... );
	}
*/
#define DUMP_ASSET( assetType, structType )																	\
	static bool Dump_##structType( const structType *asset, DumpContext &context );							\
	static const DumpRegistration s_register_##structType( assetType, []( const void *data, DumpContext &context ) {	\
		return Dump_##structType( static_cast< const structType * >( data ), context ); } );					\
	static bool Dump_##structType( const structType *asset, DumpContext &context )

/*
Defines and registers an end-of-zone flush callback for an asset type (called once after all assets are visited).
*/
#define DUMP_FLUSH( assetType, tag )																			\
	static bool Flush_##tag( DumpContext &context );															\
	static const DumpFlushRegistration s_register_flush_##tag( assetType, Flush_##tag );						\
	static bool Flush_##tag( DumpContext &context )

#endif

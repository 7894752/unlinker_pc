/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef STRUCT_TABLE_H
#define STRUCT_TABLE_H

/*
Tables with the members of every structure in a fastfile, for the comparison of two of them: src/<game>/struct_table.cpp.

	MEMBERS( XModel )
	{
		MEMBER( name ),
		MEMBER( numBones ),
		ARRAY( partClassification, object.numBones ),
		...
	};

The type of a member says how it is compared. Bytes that no member covers are compared as they are, so nothing can be forgotten.
*/

#include "engine.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

struct StructMember;
using MemberList = std::vector< StructMember >;

enum class TypeKind : uint8_t
{
	VALUE,			// number, flag or enumeration
	CHARACTERS,		// text in the structure itself
	TEXT,
	SCRIPT_STRING,
	SOUND_NAME,		// a pointer to a sound; in a fastfile there is only its name
	ASSET,			// a pointer to an asset, which is compared by itself
	POINTER,		// to one object
	ARRAY,
	STRUCTURE,
};

struct TypeInfo
{
	TypeKind kind;
	uint32_t size;
	XAssetType assetType;						// ASSET
	const TypeInfo *element;					// ARRAY, POINTER
	int count;									// ARRAY
	std::string ( *format )( const void *value );	// VALUE
	const MemberList &( *members )();			// STRUCTURE
};

// The objects around the compared member, seen from one of the two fastfiles.
class EnclosingObjects
{
public:
	struct Entry
	{
		const TypeInfo *type;
		const void *object[2];
	};

	EnclosingObjects( const std::vector< Entry > &entries, int side ) : m_entries( entries ), m_side( side ) {}

	template< typename T >
	const T &Get() const;
	template< typename T >
	bool Contain() const;

private:
	const void *Find( const TypeInfo *type ) const;		// null when there is none

	const std::vector< Entry > &m_entries;	// the innermost one is the last
	const int m_side;
};

enum class MemberUse : uint8_t
{
	IN_PLACE,
	ARRAY,			// a pointer to several objects
	OPEN_END,		// an array at the end of the object that has more elements than its declaration says
	LINK,			// a pointer to an object of an array that is compared itself
	RUNTIME,		// a pointer to memory that the game fills
	BYTES,			// not used in a fastfile
	UNDEFINED,		// the linker never sets it
	UNDEFINED_ARRAY,	// a pointer to objects that the linker never sets
	LINKER_ADDRESS,	// an address in the memory of the linker
};

struct StructMember
{
	const char *name;
	size_t offset;
	size_t size;
	const TypeInfo *type;			// of the member, or of one object of an array
	MemberUse use = MemberUse::IN_PLACE;
	const char *reason = nullptr;	// why it is undefined
	int ( *count )( const EnclosingObjects &objects ) = nullptr;
	int ( *isUsed )( const EnclosingObjects &objects ) = nullptr;	// only for the members of a union, the first one that is used counts
};

template< typename T >
const MemberList &MembersOf();		// defined by MEMBERS

// Stands for the unsigned short of a script string.
struct ScriptStringNumber
{
	unsigned short number;
};

template< typename T >
struct WithScriptStrings
{
	using Type = ScriptStringNumber;
};

template< typename T, size_t N >
struct WithScriptStrings< T[N] >
{
	using Type = typename WithScriptStrings< T >::Type[N];
};

// Asset types and their structures
#ifdef GAME_COD4
#define ASSET_STRUCTS_OF_GAME( X ) \
	X( ASSET_TYPE_SOUND_CURVE, SndCurve )
#else
#define ASSET_STRUCTS_OF_GAME( X ) \
	X( ASSET_TYPE_PHYSCONSTRAINTS, PhysConstraints ) \
	X( ASSET_TYPE_DESTRUCTIBLEDEF, DestructibleDef ) \
	X( ASSET_TYPE_PACK_INDEX, PackIndex )
#endif

#define ASSET_STRUCTS( X ) \
	X( ASSET_TYPE_XMODELPIECES, XModelPieces ) \
	X( ASSET_TYPE_PHYSPRESET, PhysPreset ) \
	X( ASSET_TYPE_XANIMPARTS, XAnimParts ) \
	X( ASSET_TYPE_XMODEL, XModel ) \
	X( ASSET_TYPE_MATERIAL, Material ) \
	X( ASSET_TYPE_TECHNIQUE_SET, MaterialTechniqueSet ) \
	X( ASSET_TYPE_IMAGE, GfxImage ) \
	X( ASSET_TYPE_SOUND, snd_alias_list_t ) \
	X( ASSET_TYPE_LOADED_SOUND, LoadedSound ) \
	X( ASSET_TYPE_CLIPMAP, clipMap_t ) \
	X( ASSET_TYPE_COMWORLD, ComWorld ) \
	X( ASSET_TYPE_GAMEWORLD_SP, GameWorldSp ) \
	X( ASSET_TYPE_GAMEWORLD_MP, GameWorldMp ) \
	X( ASSET_TYPE_MAP_ENTS, MapEnts ) \
	X( ASSET_TYPE_GFXWORLD, GfxWorld ) \
	X( ASSET_TYPE_LIGHT_DEF, GfxLightDef ) \
	X( ASSET_TYPE_FONT, Font_s ) \
	X( ASSET_TYPE_MENULIST, MenuList ) \
	X( ASSET_TYPE_MENU, menuDef_t ) \
	X( ASSET_TYPE_LOCALIZE_ENTRY, LocalizeEntry ) \
	X( ASSET_TYPE_WEAPON, WeaponDef ) \
	X( ASSET_TYPE_SNDDRIVER_GLOBALS, SndDriverGlobals ) \
	X( ASSET_TYPE_FX, FxEffectDef ) \
	X( ASSET_TYPE_IMPACT_FX, FxImpactTable ) \
	X( ASSET_TYPE_RAWFILE, RawFile ) \
	X( ASSET_TYPE_STRINGTABLE, StringTable ) \
	ASSET_STRUCTS_OF_GAME( X )

template< typename T >
inline constexpr XAssetType ASSET_TYPE_OF = ASSET_TYPE_COUNT;	// no asset
#define ASSET_TYPE_OF_STRUCT( assetType, type ) template<> inline constexpr XAssetType ASSET_TYPE_OF< type > = assetType;
ASSET_STRUCTS( ASSET_TYPE_OF_STRUCT )
#undef ASSET_TYPE_OF_STRUCT

std::string FormatSigned( long long value );
std::string FormatUnsigned( unsigned long long value );
std::string FormatFloat( float value );

template< typename T >
std::string FormatValue( const void *value )
{
	const T &number = *static_cast< const T * >( value );
	if constexpr ( std::is_floating_point_v< T > )
		return FormatFloat( number );
	else if constexpr ( std::is_enum_v< T > || std::is_signed_v< T > )
		return FormatSigned( static_cast< long long >( number ) );
	else
		return FormatUnsigned( *static_cast< const std::conditional_t< std::is_same_v< T, bool >, unsigned char, T > * >( value ) );
}

template< typename T >
constexpr TypeInfo MakeTypeInfo();

template< typename T >
inline constexpr TypeInfo TYPE_INFO = MakeTypeInfo< T >();

template< typename T >
constexpr TypeInfo MakeTypeInfo()
{
	TypeInfo info = {};
	info.size = sizeof( T );
	if constexpr ( std::is_same_v< T, ScriptStringNumber > )
		info.kind = TypeKind::SCRIPT_STRING;
	else if constexpr ( std::is_array_v< T > )
	{
		info.kind = std::is_same_v< std::remove_extent_t< T >, char > ? TypeKind::CHARACTERS : TypeKind::ARRAY;
		info.element = &TYPE_INFO< std::remove_extent_t< T > >;
		info.count = std::extent_v< T >;
	}
	else if constexpr ( std::is_pointer_v< T > )
	{
		using Target = std::remove_cv_t< std::remove_pointer_t< T > >;
		if constexpr ( std::is_same_v< Target, char > )
			info.kind = TypeKind::TEXT;
		else if constexpr ( std::is_same_v< Target, snd_alias_list_t > )
			info.kind = TypeKind::SOUND_NAME;
		else if constexpr ( ASSET_TYPE_OF< Target > != ASSET_TYPE_COUNT )
		{
			info.kind = TypeKind::ASSET;
			info.assetType = ASSET_TYPE_OF< Target >;
		}
		else
		{
			info.kind = TypeKind::POINTER;
			info.element = &TYPE_INFO< Target >;
		}
	}
	else if constexpr ( std::is_class_v< T > || std::is_union_v< T > )
	{
		info.kind = TypeKind::STRUCTURE;
		info.members = &MembersOf< T >;
	}
	else
	{
		info.kind = TypeKind::VALUE;
		info.format = &FormatValue< T >;
	}
	return info;
}

template< typename T >
const T &EnclosingObjects::Get() const
{
	const void *object = Find( &TYPE_INFO< T > );
	if ( !object )
		throw std::logic_error( "a table names a structure that is not around the object" );
	return *static_cast< const T * >( object );
}

template< typename T >
bool EnclosingObjects::Contain() const
{
	return Find( &TYPE_INFO< T > ) != nullptr;
}

constexpr StructMember Conditional( StructMember member, int ( *isUsed )( const EnclosingObjects &objects ) )
{
	member.isUsed = isUsed;
	return member;
}

#define DECLARE_MEMBERS( type )			template<> const MemberList &MembersOf< type >()

#define MEMBERS( type ) \
	namespace { struct type##Table { using Object = type; static const MemberList list; }; } \
	template<> const MemberList &MembersOf< type >() { return type##Table::list; } \
	const MemberList type##Table::list =

// "object" is the object itself, OUTER( type ) the one around it with this type
#define OUTER( type )					objects.Get< type >()
#define IS_INSIDE( type )				objects.Contain< type >()
#define TABLE_EXPRESSION( expression ) \
	[]( [[maybe_unused]] const EnclosingObjects &objects ) -> int \
	{ \
		[[maybe_unused]] const Object &object = objects.Get< Object >(); \
		return static_cast< int >( expression ); \
	}

#define TABLE_MEMBER( member, type )	#member, offsetof( Object, member ), sizeof( Object::member ), &TYPE_INFO< type >
#define TABLE_TYPE( member )			std::remove_reference_t< decltype( Object::member ) >
#define TABLE_TARGET( member )			std::remove_cv_t< std::remove_pointer_t< TABLE_TYPE( member ) > >
#define TABLE_BYTE						unsigned char

#define MEMBER( member )				StructMember{ TABLE_MEMBER( member, TABLE_TYPE( member ) ) }
#define MEMBER_AS( type, member )		StructMember{ TABLE_MEMBER( member, type ) }
#define ARRAY( member, count )			ARRAY_OF( TABLE_TARGET( member ), member, count )
#define ARRAY_OF( type, member, count )	StructMember{ TABLE_MEMBER( member, type ), MemberUse::ARRAY, nullptr, TABLE_EXPRESSION( count ) }
#define OPEN_ARRAY( member, count ) \
	StructMember{ TABLE_MEMBER( member, std::remove_extent_t< TABLE_TYPE( member ) > ), MemberUse::OPEN_END, nullptr, TABLE_EXPRESSION( count ) }
#define SCRIPT_STRING( member )			StructMember{ TABLE_MEMBER( member, WithScriptStrings< TABLE_TYPE( member ) >::Type ) }	// one or an array
#define SCRIPT_STRINGS( member, count )	ARRAY_OF( ScriptStringNumber, member, count )
#define LINK( member )					StructMember{ TABLE_MEMBER( member, TABLE_TARGET( member ) ), MemberUse::LINK }
#define RUNTIME( member )				StructMember{ TABLE_MEMBER( member, TABLE_BYTE ), MemberUse::RUNTIME }
#define BYTES( member )					StructMember{ TABLE_MEMBER( member, TABLE_BYTE ), MemberUse::BYTES }
#define UNDEFINED( member, reason )		StructMember{ TABLE_MEMBER( member, TABLE_BYTE ), MemberUse::UNDEFINED, reason }
#define UNDEFINED_ARRAY( member, count, reason ) \
	StructMember{ TABLE_MEMBER( member, TABLE_TARGET( member ) ), MemberUse::UNDEFINED_ARRAY, reason, TABLE_EXPRESSION( count ) }
#define LINKER_ADDRESS( member, reason )	StructMember{ TABLE_MEMBER( member, TABLE_BYTE ), MemberUse::LINKER_ADDRESS, reason }
#define WHEN( condition, member )		Conditional( member, TABLE_EXPRESSION( condition ) )
#define OTHERWISE( member )				WHEN( true, member )

#endif

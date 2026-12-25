/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "struct_compare.h"
#include "moved_entries.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string_view>

namespace
{
	constexpr size_t MAX_DEPTH = 2000;	// of objects inside of each other
	constexpr int EQUAL = -1;			// in StructComparison::m_compared

	template< typename T >
	T Read( const char *value )
	{
		T result;
		std::memcpy( &result, value, sizeof( result ) );
		return result;
	}

	const TypeInfo *AssetStructure( XAssetType type )
	{
		switch ( type )
		{
#define STRUCTURE_OF_ASSET( assetType, structure ) case assetType: return &TYPE_INFO< structure >;
		ASSET_STRUCTS( STRUCTURE_OF_ASSET )
#undef STRUCTURE_OF_ASSET
		case ASSET_TYPE_CLIPMAP_PVS:	return &TYPE_INFO< clipMap_t >;
		default:						throw std::logic_error( std::string( "no structure for " ) + g_assetNames[type] );
		}
	}

	std::string Quoted( const char *text )
	{
		constexpr size_t MAX_LENGTH = 120;

		if ( !text )
			return "<null>";
		std::string out = "\"";
		for ( size_t i = 0; text[i]; ++i )
		{
			if ( i == MAX_LENGTH )
				return out + "...\"";
			const unsigned char c = static_cast< unsigned char >( text[i] );
			char escaped[8];
			if ( c == '"' || c == '\\' )
				std::snprintf( escaped, sizeof( escaped ), "\\%c", c );
			else
				std::snprintf( escaped, sizeof( escaped ), c < 0x20 || c >= 0x7F ? "\\x%02X" : "%c", c );
			out += escaped;
		}
		return out + '"';
	}

	std::string BytesText( const char *bytes, size_t size )
	{
		constexpr size_t MAX_BYTES = 64;

		std::string out;
		for ( size_t i = 0; i < std::min( size, MAX_BYTES ); ++i )
		{
			char text[8];
			std::snprintf( text, sizeof( text ), i > 0 ? " %02X" : "%02X", static_cast< unsigned char >( bytes[i] ) );
			out += text;
		}
		return size > MAX_BYTES ? out + " ..." : out;
	}
}

std::string FormatSigned( long long value )
{
	return std::to_string( value );
}

std::string FormatUnsigned( unsigned long long value )
{
	char text[64];
	std::snprintf( text, sizeof( text ), value < 10 ? "%llu" : "%llu (0x%llX)", value, value );
	return text;
}

std::string FormatFloat( float value )
{
	char text[64];
	std::snprintf( text, sizeof( text ), "%.9g (0x%08X)", value, Read< uint32_t >( reinterpret_cast< const char * >( &value ) ) );
	return text;
}

const void *EnclosingObjects::Find( const TypeInfo *type ) const
{
	const auto entry = std::find_if( m_entries.rbegin(), m_entries.rend(), [type]( const Entry &e ) { return e.type == type; } );
	return entry == m_entries.rend() ? nullptr : entry->object[m_side];
}

size_t StructComparison::ObjectHash::operator()( const ObjectKey &key ) const
{
	uint64_t hash = reinterpret_cast< uintptr_t >( key.type );
	for ( const uint64_t part : { static_cast< uint64_t >( reinterpret_cast< uintptr_t >( key.a ) ), static_cast< uint64_t >( reinterpret_cast< uintptr_t >( key.b ) ),
		static_cast< uint64_t >( key.count ) } )
	{
		hash = ( hash ^ part ) * 0x9E3779B97F4A7C15ull;
		hash ^= hash >> 32;
	}
	return static_cast< size_t >( hash );
}

StructComparison::StructComparison( const LoadedZone &a, const LoadedZone &b, const CompareOptions &options, CompareReport &report ) :
	m_zoneA( a ), m_zoneB( b ), m_maxSamples( options.maxSamples ), m_report( report )
{
}

AssetComparison StructComparison::CompareAsset( XAssetType type, const std::string &name, XAssetHeader a, XAssetHeader b )
{
	AssetComparison result = { type, name };
	m_asset = &result;
	m_assetNames.push_back( std::string( g_assetNames[type] ) + ' ' + name );
	CompareObjects( *AssetStructure( type ), a.data, 1, b.data, 1, false );
	m_asset = nullptr;
	return result;
}

void StructComparison::CompareObjects( const TypeInfo &type, const void *a, int countA, const void *b, int countB, bool isArray )
{
	if ( !CompareNull( a, b ) )
		return;
	TrackTarget( type, a, b );
	if ( countA != countB )
	{
		const PathScope step( *this, { "<length>" } );
		AddDifference( [&]( int side ) { return std::to_string( side == 0 ? countA : countB ); } );
	}

	const ObjectKey key = { &type, a, b, countA == countB ? countA : -1 };
	const auto [compared, isNew] = m_compared.try_emplace( key, AssetNumber() );
	if ( !isNew )
	{
		if ( compared->second == EQUAL || compared->second == AssetNumber() )
			return;
		compared->second = AssetNumber();
	}
	if ( m_enclosing.size() >= MAX_DEPTH )
		throw std::runtime_error( "the structures are too deep to be compared" );

	const uint32_t changesBefore = m_changes;
	const char *bytesA = static_cast< const char * >( a );
	const char *bytesB = static_cast< const char * >( b );
	if ( !isArray )
		CompareValue( type, bytesA, bytesB );
	else if ( countA == countB && HasOtherOrder( type, bytesA, bytesB, countA ) )
		AddDifference( [&]( int side ) { return side == 0 ? std::to_string( countA ) + " entries" : std::string( "the same ones in another order" ); } );
	else
		CompareElements( type, bytesA, countA, bytesB, countB );
	if ( m_changes == changesBefore )
		m_compared[key] = EQUAL;
}

void StructComparison::CompareElements( const TypeInfo &type, const char *a, int countA, const char *b, int countB )
{
	const int count = std::min( countA, countB );
	if ( count <= 0 || ( IsPlain( type ) && std::memcmp( a, b, static_cast< size_t >( count ) * type.size ) == 0 ) )
		return;
	PathScope step( *this, { nullptr, 0 } );
	for ( int i = 0; i < count; ++i )
	{
		step.SetIndex( i );
		CompareValue( type, a + static_cast< size_t >( i ) * type.size, b + static_cast< size_t >( i ) * type.size );
	}
}

// That is one difference and not one for every entry. A surface with another collision tree, for example, still has the same triangles.
bool StructComparison::HasOtherOrder( const TypeInfo &type, const char *a, const char *b, int count )
{
	if ( type.kind != TypeKind::STRUCTURE || !IsPlain( type ) || count < 2 || std::memcmp( a, b, static_cast< size_t >( count ) * type.size ) == 0 )
		return false;
	const auto sortedEntries = [&]( const char *entries )
	{
		std::vector< std::string_view > sorted;
		for ( int i = 0; i < count; ++i )
			sorted.emplace_back( entries + static_cast< size_t >( i ) * type.size, type.size );
		std::ranges::sort( sorted );
		return sorted;
	};
	return sortedEntries( a ) == sortedEntries( b );
}

void StructComparison::CompareValue( const TypeInfo &type, const char *a, const char *b )
{
	if ( IsPlain( type ) && std::memcmp( a, b, type.size ) == 0 )
		return;
	switch ( type.kind )
	{
	case TypeKind::VALUE:
		AddDifference( [&]( int side ) { return type.format( side == 0 ? a : b ); } );
		break;
	case TypeKind::CHARACTERS:
		CompareCharacters( a, b, type.size );
		break;
	case TypeKind::TEXT:
		CompareTexts( Read< const char * >( a ), Read< const char * >( b ) );
		break;
	case TypeKind::SCRIPT_STRING:
		CompareScriptStrings( Read< unsigned short >( a ), Read< unsigned short >( b ) );
		break;
	case TypeKind::SOUND_NAME:
	{
		const auto *soundA = Read< const snd_alias_list_t * >( a );
		const auto *soundB = Read< const snd_alias_list_t * >( b );
		if ( CompareNull( soundA, soundB ) )
			CompareTexts( soundA->aliasName, soundB->aliasName );
		break;
	}
	case TypeKind::ASSET:
		CompareAssetNames( type.assetType, Read< void * >( a ), Read< void * >( b ) );
		break;
	case TypeKind::POINTER:
		CompareObjects( *type.element, Read< const void * >( a ), 1, Read< const void * >( b ), 1, false );
		break;
	case TypeKind::ARRAY:
		CompareElements( *type.element, a, type.count, b, type.count );
		break;
	case TypeKind::STRUCTURE:
		CompareStructure( type, a, b );
		break;
	}
}

void StructComparison::CompareStructure( const TypeInfo &type, const char *a, const char *b )
{
	const StructLayout &layout = LayoutOf( type );
	m_enclosing.push_back( { &type, { a, b } } );
	if ( layout.isUnion )
		CompareUnion( type, layout, a, b );
	else
	{
		for ( const StructMember &member : type.members() )
			CompareMember( member, a, b );
	}
	m_enclosing.pop_back();

	for ( const auto &[start, end] : layout.gaps )
	{
		if ( std::memcmp( a + start, b + start, end - start ) == 0 )
			continue;
		const std::string name = "<bytes " + std::to_string( start ) + " to " + std::to_string( end - 1 ) + ">";
		const PathScope step( *this, { name.c_str() } );
		AddToFile( m_report.padding, BytesText( a + start, end - start ), BytesText( b + start, end - start ), "" );
	}
}

void StructComparison::CompareUnion( const TypeInfo &type, const StructLayout &layout, const char *a, const char *b )
{
	const StructMember *memberA = UsedMember( type, 0 );
	const StructMember *memberB = UsedMember( type, 1 );
	if ( memberA != memberB )
	{
		const PathScope step( *this, { "<used member>" } );
		AddDifference( [&]( int side )
		{
			const StructMember *member = side == 0 ? memberA : memberB;
			return std::string( member ? member->name : "none" );
		} );
		return;
	}

	size_t end = 0;
	if ( memberA )
	{
		CompareMember( *memberA, a, b );
		end = memberA->offset + memberA->size;
	}
	if ( !layout.hasOpenEnd )
	{
		const PathScope step( *this, { "<not used>" } );
		CompareBytes( a + end, b + end, type.size - end );
	}
}

const StructMember *StructComparison::UsedMember( const TypeInfo &type, int side ) const
{
	const MemberList &members = type.members();
	const auto member = std::find_if( members.begin(), members.end(), [&]( const StructMember &m ) { return Evaluate( m.isUsed, side ) != 0; } );
	return member == members.end() ? nullptr : &*member;
}

void StructComparison::CompareMember( const StructMember &member, const char *a, const char *b )
{
	const PathScope step( *this, { member.name } );
	a += member.offset;
	b += member.offset;
	switch ( member.use )
	{
	case MemberUse::IN_PLACE:
		CompareValue( *member.type, a, b );
		break;
	case MemberUse::ARRAY:
		CompareObjects( *member.type, Read< const void * >( a ), Evaluate( member.count, 0 ), Read< const void * >( b ), Evaluate( member.count, 1 ), true );
		break;
	case MemberUse::OPEN_END:
		CompareElements( *member.type, a, Evaluate( member.count, 0 ), b, Evaluate( member.count, 1 ) );
		break;
	case MemberUse::LINK:
		if ( CompareNull( Read< const void * >( a ), Read< const void * >( b ) ) )
			TrackTarget( *member.type, Read< const void * >( a ), Read< const void * >( b ) );
		break;
	case MemberUse::RUNTIME:
		CompareRuntimePointers( member, a, b );
		break;
	case MemberUse::BYTES:
		CompareBytes( a, b, member.size );
		break;
	case MemberUse::UNDEFINED:
		AddUndefined( a, b, member.size, member.reason );
		break;
	case MemberUse::UNDEFINED_ARRAY:
		if ( CompareNull( Read< const void * >( a ), Read< const void * >( b ) ) )
			AddUndefined( Read< const char * >( a ), Read< const char * >( b ), static_cast< size_t >( Evaluate( member.count, 0 ) ) * member.type->size, member.reason );
		break;
	case MemberUse::LINKER_ADDRESS:
		if ( CompareNull( Read< const void * >( a ), Read< const void * >( b ) ) )
			AddUndefined( a, b, member.size, member.reason );
		break;
	}
}

// The data behind these pointers are not in the fastfile, but the game needs the memory.
void StructComparison::CompareRuntimePointers( const StructMember &member, const char *a, const char *b )
{
	if ( member.size == sizeof( void * ) )
	{
		CompareNull( Read< const void * >( a ), Read< const void * >( b ) );
		return;
	}
	PathScope step( *this, { nullptr, 0 } );
	for ( size_t i = 0; i < member.size / sizeof( void * ); ++i )
	{
		step.SetIndex( static_cast< int >( i ) );
		CompareNull( Read< const void * >( a + i * sizeof( void * ) ), Read< const void * >( b + i * sizeof( void * ) ) );
	}
}

void StructComparison::CompareCharacters( const char *a, const char *b, size_t size )
{
	const std::string textA( a, strnlen( a, size ) );
	const std::string textB( b, strnlen( b, size ) );
	if ( textA != textB )
		AddDifference( [&]( int side ) { return Quoted( ( side == 0 ? textA : textB ).c_str() ); } );
	else
	{
		const PathScope step( *this, { "<bytes behind the text>" } );
		CompareBytes( a + textA.size(), b + textA.size(), size - textA.size() );
	}
}

void StructComparison::CompareTexts( const char *a, const char *b )
{
	if ( a && b )
	{
		TrackTarget( TYPE_INFO< char >, a, b );
		if ( std::strcmp( a, b ) == 0 )
			return;
	}
	else if ( a == b )
		return;
	AddDifference( [&]( int side ) { return Quoted( side == 0 ? a : b ); } );
}

// When the lists of both zones have another order, all numbers are different. That is reported once, for the lists.
void StructComparison::CompareScriptStrings( unsigned int a, unsigned int b )
{
	const char *textA = m_zoneA.GetScriptString( a );
	const char *textB = m_zoneB.GetScriptString( b );
	if ( std::strcmp( textA, textB ) != 0 )
		AddDifference( [&]( int side ) { return Quoted( side == 0 ? textA : textB ); } );
	else if ( a != b && std::strcmp( m_zoneB.GetScriptString( a ), textA ) == 0 )
		AddToFile( m_report.order, std::to_string( a ), std::to_string( b ), "number of the script string" );
}

void StructComparison::CompareAssetNames( XAssetType type, void *a, void *b )
{
	if ( !CompareNull( a, b ) )
		return;
	TrackTarget( *AssetStructure( type ), a, b );
	XAssetHeader headerA;
	XAssetHeader headerB;
	headerA.data = a;
	headerB.data = b;
	const std::string nameA = DB_GetXAssetHeaderName( type, &headerA );
	const std::string nameB = DB_GetXAssetHeaderName( type, &headerB );
	if ( nameA != nameB )
		AddDifference( [&]( int side ) { return Quoted( ( side == 0 ? nameA : nameB ).c_str() ); } );
}

void StructComparison::CompareBytes( const char *a, const char *b, size_t size )
{
	if ( std::memcmp( a, b, size ) != 0 )
		AddDifference( [&]( int side ) { return BytesText( side == 0 ? a : b, size ); } );
}

bool StructComparison::CompareNull( const void *a, const void *b )
{
	if ( ( a == nullptr ) != ( b == nullptr ) )
		AddDifference( [&]( int side ) { return std::string( ( side == 0 ? a : b ) ? "<not null>" : "<null>" ); } );
	return a && b;
}

void StructComparison::TrackTarget( const TypeInfo &type, const void *a, const void *b )
{
	const auto [partnerOfA, isNewA] = m_partnersOfA.try_emplace( ObjectKey{ &type, a, nullptr, 0 }, Partner{ b, {} } );
	const auto [partnerOfB, isNewB] = m_partnersOfB.try_emplace( ObjectKey{ &type, b, nullptr, 0 }, Partner{ a, {} } );
	if ( !isNewA && partnerOfA->second.object != b )
		AddToFile( m_report.sharing, "the same as " + partnerOfA->second.use.Text(), "an own one", "" );
	if ( !isNewB && partnerOfB->second.object != a )
		AddToFile( m_report.sharing, "an own one", "the same as " + partnerOfB->second.use.Text(), "" );
	if ( !isNewA && !isNewB )
		return;

	const FirstUse use = { &m_assetNames.back(), &m_paths.emplace_back( PathText() ) };
	if ( isNewA )
		partnerOfA->second.use = use;
	if ( isNewB )
		partnerOfB->second.use = use;

	int blockA = 0;
	int blockB = 0;
	SharedData data = { 0, 0, use };
	if ( !m_zoneA.LocatePointer( a, blockA, data.offsetA ) || !m_zoneB.LocatePointer( b, blockB, data.offsetB ) )
		return;
	if ( blockA != blockB )
		AddToFile( m_report.layout, DB_GetBlockName( blockA ), DB_GetBlockName( blockB ), "block of the data" );
	else if ( blockA != XFILE_BLOCK_TEMP )
		m_sharedData[blockA].push_back( data );
}

void StructComparison::CompareDataOrder()
{
	for ( int block = 0; block < MAX_XFILE_COUNT; ++block )
	{
		std::vector< SharedData > &data = m_sharedData[block];
		std::sort( data.begin(), data.end(), []( const SharedData &x, const SharedData &y )
			{ return std::pair( x.offsetA, x.offsetB ) < std::pair( y.offsetA, y.offsetB ); } );
		std::vector< uint32_t > places;
		for ( const SharedData &entry : data )
			places.push_back( entry.offsetB );
		for ( const size_t moved : FindMovedEntries( places ) )
		{
			m_report.order.Add( { data[moved].use.Text(), std::to_string( data[moved].offsetA ), std::to_string( data[moved].offsetB ),
				std::string( "place of the data in the block \"" ) + DB_GetBlockName( block ) + '"' }, m_maxSamples );
		}
	}
}

template< typename Describe >
void StructComparison::AddDifference( const Describe &describe )
{
	++m_changes;
	CompareDifferences &differences = m_asset->different;
	++differences.count;
	if ( differences.samples.size() < m_maxSamples )
		differences.samples.push_back( { PathText(), describe( 0 ), describe( 1 ), "" } );
}

void StructComparison::AddUndefined( const char *a, const char *b, size_t size, const char *reason )
{
	if ( std::memcmp( a, b, size ) == 0 )
		return;
	++m_changes;
	m_asset->undefined.Add( { PathText(), BytesText( a, size ), BytesText( b, size ), reason }, m_maxSamples );
}

void StructComparison::AddToFile( CompareDifferences &differences, std::string a, std::string b, const char *note )
{
	++m_changes;
	differences.Add( { m_assetNames.back() + " :: " + PathText(), std::move( a ), std::move( b ), note }, m_maxSamples );
}

int StructComparison::Evaluate( int ( *expression )( const EnclosingObjects &objects ), int side ) const
{
	return expression( EnclosingObjects( m_enclosing, side ) );
}

bool StructComparison::IsPlain( const TypeInfo &type )
{
	switch ( type.kind )
	{
	case TypeKind::VALUE:
	case TypeKind::CHARACTERS:
		return true;
	case TypeKind::ARRAY:
		return IsPlain( *type.element );
	case TypeKind::STRUCTURE:
		return LayoutOf( type ).isPlain;
	default:
		return false;
	}
}

const StructComparison::StructLayout &StructComparison::LayoutOf( const TypeInfo &type )
{
	if ( const auto known = m_layouts.find( &type ); known != m_layouts.end() )
		return known->second;

	StructLayout layout;
	std::vector< std::pair< size_t, size_t > > members;
	size_t end = type.size;
	for ( const StructMember &member : type.members() )
	{
		const bool isInPlace = member.use == MemberUse::IN_PLACE;
		layout.isUnion |= member.isUsed != nullptr;
		layout.isPlain &= !member.isUsed && ( member.use == MemberUse::BYTES || ( isInPlace && IsPlain( *member.type ) ) );
		if ( member.use == MemberUse::OPEN_END || ( isInPlace && member.type->kind == TypeKind::STRUCTURE && LayoutOf( *member.type ).hasOpenEnd ) )
		{
			layout.hasOpenEnd = true;
			end = std::min( end, member.offset );
		}
		members.push_back( { member.offset, member.offset + member.size } );
	}

	if ( !layout.isUnion )
	{
		std::sort( members.begin(), members.end() );
		size_t covered = 0;
		for ( const auto &[start, stop] : members )
		{
			if ( covered < start && covered < end )
				layout.gaps.push_back( { covered, start } );
			covered = std::max( covered, stop );
		}
		if ( covered < end )
			layout.gaps.push_back( { covered, end } );
	}
	return m_layouts.emplace( &type, std::move( layout ) ).first->second;
}

std::string StructComparison::PathText() const
{
	std::string path;
	for ( const PathStep &step : m_path )
	{
		if ( !step.name )
			path += '[' + std::to_string( step.index ) + ']';
		else
			path += ( path.empty() ? "" : "." ) + std::string( step.name );
	}
	return path;
}

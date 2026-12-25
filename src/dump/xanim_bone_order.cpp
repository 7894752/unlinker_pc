/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "xanim_bone_order.h"

#include "engine.h"
#include "core/dump.h"
#include "core/text.h"
#include "script_string_nodes.h"
#include "xanim_tracks.h"

#include <algorithm>
#include <climits>
#include <cstring>
#include <iterator>
#include <numeric>
#include <tuple>

namespace
{
	// more than any fastfile of the games has
	constexpr size_t MAX_SOURCES = 5000;

	constexpr int MAX_STRINGS = 0x10000;

	// Bones at the top of the skeleton in all original files. The other bones lie at least so many levels deeper.
	constexpr struct
	{
		const char *name;
		int distance;
	} ROOTS[] = { { "tag_origin", 1 }, { "tag_sync", 0 } };

	/*
	Finds the depths of the bones of one animation. The sources give rules of the kind "this bone is at least so many levels below that
	one".
	*/
	class BoneLevels
	{
	public:
		explicit BoneLevels( const std::vector< uint16_t > &names );

		int CountKnownBones( const XAnimBoneOrder::Source &source ) const;

		// Leaves everything as it is if the source contradicts the ones before: then it has another skeleton.
		void Add( const XAnimBoneOrder::Source &source );

		std::vector< int > GetLevels() const;

	private:
		struct Rule
		{
			int above;
			int below;
			int distance;
		};

		void FindNewRules( const XAnimBoneOrder::Source &source, std::vector< Rule > &rules ) const;
		bool AddRule( const Rule &rule );

		int GetDistance( int above, int below ) const { return m_distances[above * m_count + below]; }
		bool HasBonesBehind( int bone ) const;

		const int m_count;
		std::vector< int > m_boneOfName;		// for every script string, -1 for those that are no bone of the animation
		std::vector< int16_t > m_distances;		// how far a bone is below another one at least, for all pairs; very small if unknown
	};

	BoneLevels::BoneLevels( const std::vector< uint16_t > &names )
		: m_count( static_cast< int >( names.size() ) ), m_boneOfName( MAX_STRINGS, -1 )
	{
		constexpr int16_t UNKNOWN = -1000;
		m_distances.assign( m_count * m_count, UNKNOWN );
		for ( int bone = 0; bone < m_count; ++bone )
		{
			m_boneOfName[names[bone]] = bone;
			m_distances[bone * m_count + bone] = 0;
		}
	}

	int BoneLevels::CountKnownBones( const XAnimBoneOrder::Source &source ) const
	{
		return static_cast< int >( std::count_if( source.names.begin(), source.names.end(), [&]( uint16_t name ) { return m_boneOfName[name] >= 0; } ) );
	}

	void BoneLevels::FindNewRules( const XAnimBoneOrder::Source &source, std::vector< Rule > &rules ) const
	{
		const auto add = [&]( int above, int below, int distance ) {
			if ( distance > GetDistance( above, below ) )
				rules.push_back( { above, below, distance } );
		};
		for ( const auto &list : source.lists )
		{
			int previous = -1;
			int previousDepth = 0;
			for ( const auto &[name, depth] : list )
			{
				const int bone = m_boneOfName[name];
				if ( bone < 0 )
					continue;
				if ( previous >= 0 )
					add( previous, bone, depth - previousDepth );
				previous = bone;
				previousDepth = depth;
			}
		}
		for ( const auto &[childName, parentName] : source.parents )
		{
			const int child = m_boneOfName[childName];
			const int parent = m_boneOfName[parentName];
			if ( child < 0 || parent < 0 )
				continue;
			add( parent, child, 1 );
			add( child, parent, -1 );
		}
	}

	// Returns false if the rule contradicts the others.
	bool BoneLevels::AddRule( const Rule &rule )
	{
		if ( rule.distance <= GetDistance( rule.above, rule.below ) )
			return true;
		if ( GetDistance( rule.below, rule.above ) + rule.distance > 0 )
			return false;

		// everything above the first bone is now also above everything that is below the second one
		const int16_t *below = &m_distances[rule.below * m_count];
		for ( int top = 0; top < m_count; ++top )
		{
			int16_t *distances = &m_distances[top * m_count];
			const int offset = distances[rule.above] + rule.distance;
			for ( int bone = 0; bone < m_count; ++bone )
				distances[bone] = std::max( distances[bone], static_cast< int16_t >( below[bone] + offset ) );
		}
		return true;
	}

	void BoneLevels::Add( const XAnimBoneOrder::Source &source )
	{
		std::vector< Rule > rules;
		FindNewRules( source, rules );
		if ( rules.empty() )
			return;
		std::vector< int16_t > oldDistances = m_distances;
		if ( !std::all_of( rules.begin(), rules.end(), [&]( const Rule &rule ) { return AddRule( rule ); } ) )
			m_distances = std::move( oldDistances );
	}

	// Bones that have to be on the same level do not count.
	bool BoneLevels::HasBonesBehind( int bone ) const
	{
		for ( int other = 0; other < m_count; ++other )
		{
			if ( GetDistance( bone, other ) >= 0 && GetDistance( other, bone ) < 0 )
				return true;
		}
		return false;
	}

	/*
	The rules often leave more than one level for a bone. In the original files it is nearly always the deepest one that the bones behind it
	allow.
	*/
	std::vector< int > BoneLevels::GetLevels() const
	{
		std::vector< int > smallest( m_count, 0 );
		for ( int above = 0; above < m_count; ++above )
		{
			for ( int bone = 0; bone < m_count; ++bone )
				smallest[bone] = std::max( smallest[bone], GetDistance( above, bone ) );
		}

		std::vector< int > levels( m_count, INT_MAX );
		for ( int last = 0; last < m_count; ++last )
		{
			if ( HasBonesBehind( last ) )
				continue;
			for ( int bone = 0; bone < m_count; ++bone )
				levels[bone] = std::min( levels[bone], smallest[last] - GetDistance( bone, last ) );
		}
		return levels;
	}
}

XAnimBoneOrder::XAnimBoneOrder( const DumpContext &context ) : m_context( context ), m_firstPlaces( MAX_STRINGS, INT_MAX )
{
	FindFirstPlaces();
	for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_XMODEL ); ++i )
		AddSource( ReadModel( *static_cast< const XModel * >( context.AssetAt( ASSET_TYPE_XMODEL, i ) ) ) );
	for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_XANIMPARTS ); ++i )
		AddSource( ReadAnimation( *static_cast< const XAnimParts * >( context.AssetAt( ASSET_TYPE_XANIMPARTS, i ) ) ) );
	FindWeaponModels();
}

// The linker loaded the assets in the order of the asset list.
void XAnimBoneOrder::FindFirstPlaces()
{
	const auto enter = [&]( const uint16_t *names, int count, int place ) {
		for ( int i = 0; i < count && place >= 0; ++i )
			m_firstPlaces[names[i]] = std::min( m_firstPlaces[names[i]], place );
	};
	for ( size_t i = 0; i < m_context.AssetCount( ASSET_TYPE_XMODEL ); ++i )
	{
		const XModel &model = *static_cast< const XModel * >( m_context.AssetAt( ASSET_TYPE_XMODEL, i ) );
		enter( model.boneNames, model.numBones, m_context.ListPlace( ASSET_TYPE_XMODEL, &model ) );
	}
	for ( size_t i = 0; i < m_context.AssetCount( ASSET_TYPE_XANIMPARTS ); ++i )
	{
		const XAnimParts &anim = *static_cast< const XAnimParts * >( m_context.AssetAt( ASSET_TYPE_XANIMPARTS, i ) );
		enter( anim.names, anim.boneCount[TRACK_ALL], m_context.ListPlace( ASSET_TYPE_XANIMPARTS, &anim ) );
	}
}

// The animations of a weapon move its models: the hands and the guns.
void XAnimBoneOrder::FindWeaponModels()
{
	for ( size_t i = 0; i < m_context.AssetCount( ASSET_TYPE_WEAPON ); ++i )
	{
		const WeaponDef &weapon = *static_cast< const WeaponDef * >( m_context.AssetAt( ASSET_TYPE_WEAPON, i ) );
		std::set< int > sources;
		const auto add = [&]( const XModel *model ) {
			const int source = model ? AddSource( ReadModel( *model ) ) : -1;
			if ( source >= 0 )
				sources.insert( source );
		};
		add( weapon.handXModel );
		std::for_each( std::begin( weapon.gunXModel ), std::end( weapon.gunXModel ), add );
		for ( const char *anim : weapon.szXAnims )
			m_weaponSources[AssetKey( View( anim ) )].insert( sources.begin(), sources.end() );
	}
}

void XAnimBoneOrder::AddList( const uint16_t *names, int count, Source &source ) const
{
	if ( count < 2 )
		return;
	std::vector< ListedBone > &list = source.lists.emplace_back();
	int depth = 0;
	for ( int i = 0; i < count; ++i )
	{
		if ( i > 0 && std::strcmp( m_context.ScriptString( names[i] ), m_context.ScriptString( names[i - 1] ) ) < 0 )
			++depth;
		list.push_back( { names[i], depth } );
	}
}

XAnimBoneOrder::Source XAnimBoneOrder::ReadModel( const XModel &model ) const
{
	Source source;
	source.names.assign( model.boneNames, model.boneNames + model.numBones );
	AddList( model.boneNames, model.numBones, source );
	for ( int bone = model.numRootBones; bone < model.numBones; ++bone )
	{
		const int parent = bone - model.parentList[bone - model.numRootBones];
		if ( parent >= 0 )
			source.parents.push_back( { model.boneNames[bone], model.boneNames[parent] } );
	}
	return source;
}

XAnimBoneOrder::Source XAnimBoneOrder::ReadAnimation( const XAnimParts &anim ) const
{
	Source source;
	source.names.assign( anim.names, anim.names + anim.boneCount[TRACK_ALL] );
	std::sort( source.names.begin(), source.names.end() );		// so that animations with the same lists are equal
	int first = 0;
	for ( int type = TRACK_NO_QUAT; type <= TRACK_FULL_QUAT_SINGLE_KEY; ++type )
	{
		const int count = std::min< int >( anim.boneCount[type], anim.boneCount[TRACK_ALL] - first );
		AddList( anim.names + first, count, source );
		first += count;
	}
	AddNewNames( anim, source );
	return source;
}

/*
The linker enters all names of an animation at once, so those that no earlier asset has stand in the string table one behind the other. A gap
between them means that not all of them came with this animation: a model of another fastfile, which is not in the asset list, had some of
them before. So each part is a list of its own.
*/
void XAnimBoneOrder::AddNewNames( const XAnimParts &anim, Source &source ) const
{
	const int place = m_context.ListPlace( ASSET_TYPE_XANIMPARTS, &anim );
	std::vector< uint16_t > names;
	std::copy_if( anim.names, anim.names + anim.boneCount[TRACK_ALL], std::back_inserter( names ),
		[&]( uint16_t name ) { return m_firstPlaces[name] == place && !CanBeLater( name ); } );
	std::sort( names.begin(), names.end() );

	const auto isGap = [&]( uint16_t a, uint16_t b ) { return b != a + 1 && !( b == a + 2 && CanBeLater( a + 1 ) ); };
	for ( auto first = names.begin(); first != names.end(); )
	{
		const auto last = std::adjacent_find( first, names.end(), isGap );
		const auto end = last == names.end() ? last : last + 1;
		AddList( &*first, static_cast< int >( end - first ), source );
		first = end;
	}
}

// A long string starts at an even node. When it leaves out the node in front of it, the next short string gets that one and stands in the table
// before the long one, although it came later.
bool XAnimBoneOrder::CanBeLater( int string ) const
{
	return CountStringNodes( m_context.ScriptString( string ) ) < CountStringNodes( m_context.ScriptString( string + 1 ) );
}

// Many animations have the same lists. Returns the index of the source, -1 if it tells nothing.
int XAnimBoneOrder::AddSource( Source source )
{
	if ( source.lists.empty() )
		return -1;
	const auto found = std::find( m_sources.begin(), m_sources.end(), source );
	if ( found != m_sources.end() )
		return static_cast< int >( found - m_sources.begin() );
	if ( m_sources.size() >= MAX_SOURCES )
		return -1;
	m_sources.push_back( std::move( source ) );
	return static_cast< int >( m_sources.size() ) - 1;
}

// A source that puts all other bones behind the root.
XAnimBoneOrder::Source XAnimBoneOrder::MakeRoot( const std::vector< uint16_t > &names, const char *root, int distance ) const
{
	Source source;
	const auto isRoot = [&]( uint16_t name ) { return std::strcmp( m_context.ScriptString( name ), root ) == 0; };
	const auto found = std::find_if( names.begin(), names.end(), isRoot );
	if ( found != names.end() )
	{
		for ( uint16_t name : names )
		{
			if ( name != *found )
				source.lists.push_back( { { *found, 0 }, { name, distance } } );
		}
	}
	return source;
}

/*
The sources that are most likely to have the same skeleton come first: other animations with the same bones, then the models of the weapon
that has the animation, then those with the most bones in common and the fewest others. A weapon can also borrow the animations of another
gun, so a model only counts as its own if the animation has most of its bones.
*/
std::vector< int > XAnimBoneOrder::FindLevels( const std::vector< uint16_t > &names, const std::set< int > &weaponSources ) const
{
	BoneLevels skeleton( names );
	std::vector< std::pair< std::tuple< bool, bool, int, size_t >, const Source * > > sources;
	for ( size_t i = 0; i < m_sources.size(); ++i )
	{
		const Source &source = m_sources[i];
		const int count = skeleton.CountKnownBones( source );
		const bool isWeapon = weaponSources.contains( static_cast< int >( i ) ) && 2 * count > static_cast< int >( source.names.size() );
		if ( count > 1 )
			sources.push_back( { { source.names != names, !isWeapon, -count, source.names.size() }, &source } );
	}
	std::stable_sort( sources.begin(), sources.end(), []( const auto &a, const auto &b ) { return a.first < b.first; } );
	for ( const auto &[order, source] : sources )
		skeleton.Add( *source );
	for ( const auto &root : ROOTS )
		skeleton.Add( MakeRoot( names, root.name, root.distance ) );
	return skeleton.GetLevels();
}

std::vector< int > XAnimBoneOrder::Find( const XAnimParts &anim )
{
	const int boneCount = anim.boneCount[TRACK_ALL];
	std::vector< uint16_t > names( anim.names, anim.names + boneCount );
	std::sort( names.begin(), names.end() );
	const auto weapon = m_weaponSources.find( AssetKey( View( anim.name ) ) );
	const std::set< int > weaponSources = weapon != m_weaponSources.end() ? weapon->second : std::set< int >();
	std::vector< int > &levels = m_levels[{ names, weaponSources }];
	if ( levels.empty() )
		levels = FindLevels( names, weaponSources );

	const auto getLevel = [&]( int bone ) { return levels[std::lower_bound( names.begin(), names.end(), anim.names[bone] ) - names.begin()]; };
	std::vector< int > order( boneCount );
	std::iota( order.begin(), order.end(), 0 );
	std::stable_sort( order.begin(), order.end(), [&]( int a, int b ) {
		if ( getLevel( a ) != getLevel( b ) )
			return getLevel( a ) < getLevel( b );
		return std::strcmp( m_context.ScriptString( anim.names[a] ), m_context.ScriptString( anim.names[b] ) ) < 0;
	} );

	// bones of the same kind have to stay in the order of the fastfile, also when their names make no sense
	int firstOfType[TRACK_SMALL_TRANS];
	std::exclusive_scan( anim.boneCount, anim.boneCount + TRACK_SMALL_TRANS, firstOfType, 0 );
	std::vector< int > nextOfType( firstOfType, firstOfType + TRACK_SMALL_TRANS );
	for ( int &bone : order )
	{
		const auto type = std::upper_bound( firstOfType, firstOfType + TRACK_SMALL_TRANS, bone ) - firstOfType - 1;
		bone = nextOfType[type]++;
	}
	return order;
}

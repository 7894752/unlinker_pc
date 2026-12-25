/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "effect_order.h"
#include "asset_uses.h"
#include "text.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <tuple>

namespace
{
	constexpr int MAX_ELEMENTS = 32;	// the linker does not accept more
	constexpr int MAX_DEPTH = 16;		// far more than any real effect has
	constexpr int UNKNOWN = -1;
	constexpr int RUN_MASK = 0xC0;
	constexpr int RUN_RELATIVE_TO_SPAWN = 0x40;

	// calls handle( type, name ) for everything that an element shows, in the order of its file
	template< typename Handler >
	void ForEachVisual( const FxElemDef &elem, Handler handle )
	{
		for ( int i = 0; i < elem.visualCount; ++i )
		{
			if ( elem.elemType == FX_ELEM_TYPE_DECAL )
			{
				for ( const Material *material : elem.visuals.markArray[i].materials )
				{
					if ( material )
						handle( ASSET_TYPE_MATERIAL, material->info.name );
				}
				continue;
			}
			const FxElemVisuals &visual = elem.visualCount == 1 ? elem.visuals.instance : elem.visuals.array[i];
			if ( !visual.anonymous || elem.elemType == FX_ELEM_TYPE_SOUND || elem.elemType == FX_ELEM_TYPE_OMNI_LIGHT )
				continue;
			if ( elem.elemType == FX_ELEM_TYPE_RUNNER )
				handle( ASSET_TYPE_FX, visual.effectDef.name );
			else if ( elem.elemType == FX_ELEM_TYPE_MODEL )
				handle( ASSET_TYPE_XMODEL, visual.model->name );
			else
				handle( ASSET_TYPE_MATERIAL, visual.material->info.name );
		}
	}

	// true for an asset that never has a line of its own in a zone list
	bool NeedsUser( const ZoneAsset &asset )
	{
		return asset.type == ASSET_TYPE_TECHNIQUE_SET || ( IsStub( asset ) && ( asset.type == ASSET_TYPE_FX || asset.type == ASSET_TYPE_XMODEL ) );
	}

	// true when the linker made one element out of the other for an effect that emits it
	bool IsEmittedCopy( const FxElemDef &copy, const FxElemDef &elem )
	{
		FxElemDef expected = elem;
		if ( ( expected.flags & RUN_MASK ) == RUN_RELATIVE_TO_SPAWN )
			expected.flags &= ~RUN_MASK;
		if ( !expected.velSamples != !copy.velSamples || !expected.visSamples != !copy.visSamples )
			return false;
		expected.velSamples = copy.velSamples;
		expected.visSamples = copy.visSamples;
		expected.visuals = copy.visuals;
		expected.effectOnImpact = copy.effectOnImpact;
		expected.effectOnDeath = copy.effectOnDeath;
		expected.effectEmitted = copy.effectEmitted;
		expected.trailDef = copy.trailDef;
		return std::memcmp( &expected, &copy, sizeof( copy ) ) == 0
			&& ( !copy.velSamples || std::memcmp( elem.velSamples, copy.velSamples, sizeof( *copy.velSamples ) * ( copy.velIntervalCount + 1 ) ) == 0 )
			&& ( !copy.visSamples || std::memcmp( elem.visSamples, copy.visSamples, sizeof( *copy.visSamples ) * ( copy.visStateIntervalCount + 1 ) ) == 0 );
	}
}

/*
Loads one effect like the linker does: element by element, and of each element first the effects on impact and on death, then the emitted
effect and at last the things that it shows. Everything that is not yet in the asset list must come next in it.
*/
class EffectOrder::Search
{
public:
	// canGuess: also try emitted effects that the fastfile does not name when the emitted elements do not prove them
	Search( EffectOrder &order, const Load &load, bool canGuess )
		: m_order( order )
		, m_assets( order.m_zone.allAssets )
		, m_effect( load.first )
		, m_def( *order.m_zone.allAssets[load.first].header.fx )
		, m_canGuess( canGuess )
	{
		const int elemCount = m_def.elemDefCountLooping + m_def.elemDefCountOneShot;
		for ( int elem = 0; elem < elemCount; ++elem )
		{
			if ( m_def.elemDefs[elem].effectEmitted.name )
				m_namedEmissions.insert( order.ListPlace( ASSET_TYPE_FX, m_def.elemDefs[elem].effectEmitted.name ) );
		}
		m_emitsForeignEffect = std::any_of( m_namedEmissions.begin(), m_namedEmissions.end(),
			[&]( int effect ) { return effect >= 0 && IsStub( m_assets[effect] ); } );
		m_hasOrder = elemCount <= MAX_ELEMENTS && PlaceElements( 0, 0, load.second, 0 );
	}

	std::optional< std::vector< Step > > TakeOrder()
	{
		return m_hasOrder ? std::optional( std::move( m_steps ) ) : std::nullopt;
	}

private:
	// Places the remaining elements when so many of each kind, so many entries of the asset list and so many of the emitted elements behind
	// the others are done. Tries the looping elements first, so an effect keeps the order of the fastfile if nothing speaks against it
	bool PlaceElements( int looping, int oneShot, int entry, int emitted )
	{
		if ( looping == m_def.elemDefCountLooping && oneShot == m_def.elemDefCountOneShot )
			return ( emitted == UNKNOWN || emitted == m_def.elemDefCountEmission ) && IsOnlyPhysicsLeft( entry );
		if ( !m_tried.emplace( looping, oneShot, entry, emitted ).second )
			return false;
		return ( looping < m_def.elemDefCountLooping && PlaceElement( looping, looping + 1, oneShot, entry, emitted ) )
			|| ( oneShot < m_def.elemDefCountOneShot && PlaceElement( m_def.elemDefCountLooping + oneShot, looping, oneShot + 1, entry, emitted ) );
	}

	bool PlaceElement( int elem, int looping, int oneShot, int entry, int emitted )
	{
		for ( Step &step : LoadElement( elem, entry, emitted ) )
		{
			const bool isNewEmission = step.emission >= 0
				&& std::none_of( m_steps.begin(), m_steps.end(), [&]( const Step &done ) { return done.emission == step.emission; } );
			int newEmitted = emitted;
			if ( isNewEmission && emitted != UNKNOWN )
			{
				if ( IsStub( m_assets[step.emission] ) )
					newEmitted = UNKNOWN;
				else if ( IsEmittedNext( step.emission, emitted ) )
					newEmitted += m_assets[step.emission].header.fx->elemDefCountOneShot;
				else
					continue;
			}
			const int end = step.end;
			m_steps.push_back( std::move( step ) );
			if ( PlaceElements( looping, oneShot, end, newEmitted ) )
				return true;
			m_steps.pop_back();
		}
		return false;
	}

	// a step for every place in the asset list where the linker can be after this element
	std::vector< Step > LoadElement( int elem, int entry, int emitted )
	{
		Step start;
		start.elem = elem;
		start.end = entry;
		std::vector< Step > steps = LoadElement( start, emitted );
		if ( m_canGuess && !m_def.elemDefs[elem].effectOnImpact.name && LoadHiddenImpact( start ) )
		{
			std::vector< Step > others = LoadElement( start, emitted );
			std::move( others.begin(), others.end(), std::back_inserter( steps ) );
		}
		return steps;
	}

	std::vector< Step > LoadElement( const Step &start, int emitted )
	{
		const FxElemDef &def = m_def.elemDefs[start.elem];
		std::vector< Step > steps{ start };
		if ( def.effectOnImpact.name && def.effectOnImpact.name[0] )
			steps = LoadEffect( steps, def.effectOnImpact.name );
		if ( def.effectOnDeath.name && def.effectOnDeath.name[0] )
			steps = LoadEffect( steps, def.effectOnDeath.name );
		if ( def.effectEmitted.name && def.effectEmitted.name[0] )
		{
			steps = LoadEffect( steps, def.effectEmitted.name );
			for ( Step &step : steps )
				step.emission = m_order.ListPlace( ASSET_TYPE_FX, def.effectEmitted.name );
		}
		else if ( !steps.empty() && ( def.emitDist.base != 0 || def.emitDist.amplitude != 0 ) )
		{
			AddHiddenEmissions( steps, emitted );
		}
		ForEachVisual( def, [&]( XAssetType type, const char *name )
		{
			steps = type == ASSET_TYPE_FX ? LoadEffect( steps, name ) : LoadModelOrMaterial( steps, type, name );
		} );
		return steps;
	}

	// false when no unknown effect comes next in the asset list
	bool LoadHiddenImpact( Step &step )
	{
		int effect = step.end;
		while ( effect < m_effect && !m_order.m_isHidden[effect] )
			++effect;
		if ( !CanLoadEffect( effect, step.end ) )
			return false;
		step.loads.emplace_back( effect, step.end );
		step.end = effect + 1;
		step.hiddenImpact = effect;
		return true;
	}

	std::vector< Step > LoadEffect( const std::vector< Step > &steps, std::string_view name )
	{
		const int effect = m_order.ListPlace( ASSET_TYPE_FX, name );
		std::vector< Step > next;
		for ( const Step &step : steps )
		{
			if ( effect < step.end )
				next.push_back( step );	// it is already there
			else if ( CanLoadEffect( effect, step.end ) )
				AddStep( next, step, effect + 1 ).loads.emplace_back( effect, step.end );
		}
		return next;
	}

	bool CanLoadEffect( int effect, int entry )
	{
		if ( effect >= m_effect )
			return false;
		if ( !IsStub( m_assets[effect] ) )
			return m_order.FindOrder( Load( effect, entry ) ) != nullptr;
		// nobody knows what an effect of another fastfile uses
		return std::all_of( m_assets.begin() + entry, m_assets.begin() + effect, []( const ZoneAsset &asset )
		{
			return asset.type == ASSET_TYPE_TECHNIQUE_SET || asset.type == ASSET_TYPE_XMODEL || asset.type == ASSET_TYPE_FX || asset.type == ASSET_TYPE_PHYSPRESET;
		} );
	}

	void AddHiddenEmissions( std::vector< Step > &steps, int emitted )
	{
		if ( emitted == m_def.elemDefCountEmission || ( !m_canGuess && ( emitted == UNKNOWN || m_emitsForeignEffect ) ) )
			return;
		const Step step = steps[0];
		for ( int effect = 0; effect < m_effect; ++effect )
		{
			if ( m_assets[effect].type != ASSET_TYPE_FX || ( !m_canGuess && m_namedEmissions.contains( effect ) ) )
				continue;
			if ( effect >= step.end && CanLoadEffect( effect, step.end ) )
			{
				AddStep( steps, step, effect + 1 ).loads.emplace_back( effect, step.end );
				steps.back().emission = effect;
			}
			else if ( effect < step.end && !IsStub( m_assets[effect] ) && m_assets[effect].header.fx->elemDefCountOneShot > 0
				&& emitted != UNKNOWN && IsEmittedNext( effect, emitted ) )
			{
				AddStep( steps, step, step.end ).emission = effect;
			}
		}
		if ( const int effect = m_canGuess ? EmissionOfTwin() : -1; effect >= 0 && effect < step.end )
			AddStep( steps, step, step.end ).emission = effect;
	}

	// the emitted effect of an earlier effect that has the same emitted elements
	int EmissionOfTwin()
	{
		for ( int effect = 0; effect < m_effect; ++effect )
		{
			if ( m_assets[effect].type != ASSET_TYPE_FX || IsStub( m_assets[effect] ) )
				continue;
			const FxEffectDef &def = *m_assets[effect].header.fx;
			const FxElemDef *copy = def.elemDefs + def.elemDefCountLooping + def.elemDefCountOneShot;
			const FxElemDef *ownCopy = m_def.elemDefs + m_def.elemDefCountLooping + m_def.elemDefCountOneShot;
			if ( def.elemDefCountEmission != m_def.elemDefCountEmission || !std::equal( copy, copy + def.elemDefCountEmission, ownCopy, IsEmittedCopy ) )
				continue;
			if ( const std::vector< Step > *steps = m_order.FindOrder( Load( effect, m_order.BeginOf( effect, 0 ) ) ) )
			{
				for ( const Step &step : *steps )
				{
					if ( step.emission >= 0 )
						return step.emission;
				}
			}
		}
		return -1;
	}

	// true when the emitted elements behind the others go on with copies of this effect
	bool IsEmittedNext( int effect, int emitted ) const
	{
		const FxEffectDef &def = *m_assets[effect].header.fx;
		if ( def.elemDefCountOneShot > m_def.elemDefCountEmission - emitted )
			return false;
		const FxElemDef *copy = m_def.elemDefs + m_def.elemDefCountLooping + m_def.elemDefCountOneShot + emitted;
		const FxElemDef *elem = def.elemDefs + def.elemDefCountLooping;
		return std::equal( copy, copy + def.elemDefCountOneShot, elem, IsEmittedCopy );
	}

	std::vector< Step > LoadModelOrMaterial( const std::vector< Step > &steps, XAssetType type, std::string_view name )
	{
		const Brought &brought = m_order.BroughtBy( type, name );
		const bool canGoOn = brought.anyTechniqueSet && m_order.ListPlace( type, name ) < 0;	// else its own entry is the last one
		std::vector< Step > next;
		for ( const Step &step : steps )
		{
			int end = step.end;
			for ( auto known = brought.entries.lower_bound( end ); known != brought.entries.end() && *known < m_effect; ++known )
				end = *known + 1;
			bool isExplained = true;
			for ( int entry = step.end; entry < end; ++entry )
				isExplained &= brought.entries.contains( entry ) || ( brought.anyTechniqueSet && m_assets[entry].type == ASSET_TYPE_TECHNIQUE_SET );
			if ( !isExplained )
				continue;
			AddStep( next, step, end );
			while ( canGoOn && m_assets[end].type == ASSET_TYPE_TECHNIQUE_SET )
				AddStep( next, step, ++end );
		}
		return next;
	}

	static Step &AddStep( std::vector< Step > &steps, const Step &step, int end )
	{
		steps.push_back( step );
		steps.back().end = end;
		return steps.back();
	}

	// the physics of the models are loaded after the last element
	bool IsOnlyPhysicsLeft( int entry ) const
	{
		while ( entry < m_effect && m_assets[entry].type == ASSET_TYPE_PHYSPRESET )
			++entry;
		return entry == m_effect;
	}

	EffectOrder &m_order;
	const std::vector< ZoneAsset > &m_assets;
	int m_effect;
	const FxEffectDef &m_def;
	bool m_canGuess;
	std::set< int > m_namedEmissions;
	bool m_emitsForeignEffect;	// nobody knows how many of the emitted elements belong to it
	std::vector< Step > m_steps;
	std::set< std::tuple< int, int, int, int > > m_tried;
	bool m_hasOrder;
};

EffectOrder::EffectOrder( const LoadedZone &zone, const AssetIndex &index, ForeignTechniqueSet foreignTechniqueSet )
	: m_zone( zone )
	, m_index( index )
	, m_foreignTechniqueSet( std::move( foreignTechniqueSet ) )
{
	while ( m_listed < static_cast< int >( zone.allAssets.size() ) && zone.allAssets[m_listed].topLevel )
	{
		const ZoneAsset &asset = zone.allAssets[m_listed];
		m_listPlace[asset.type].emplace( AssetKey( WithoutStubMark( DB_GetXAssetHeaderName( asset.type, &asset.header ) ) ), m_listed );
		++m_listed;
	}

	std::vector< std::vector< int > > users( m_listed );
	for ( int user = 0; user < static_cast< int >( zone.allAssets.size() ); ++user )
	{
		for ( const AssetName &used : UsesOf( user ) )
		{
			if ( const int place = ListPlace( used.type, used.name ); place >= 0 )
				users[place].push_back( user );
		}
	}
	m_isHidden.resize( m_listed );
	for ( int entry = m_listed - 1; entry >= 0; --entry )
		m_isHidden[entry] = zone.allAssets[entry].type == ASSET_TYPE_FX && !HasLoader( entry, users[entry] );
}

bool EffectOrder::HasLoader( int effect, const std::vector< int > &users )
{
	if ( IsEffect( effect ) )
		return std::any_of( users.begin(), users.end(), [&]( int user ) { return IsLoadedBy( effect, user ); } );

	// Nobody knows what the effects of other fastfiles load, so only an own effect that comes next can be the hidden loader of this one. When
	// that one has no known loader itself, something else has loaded both
	if ( !users.empty() )
		return true;
	const auto canBelongToEffect = []( XAssetType type )
	{
		return type == ASSET_TYPE_TECHNIQUE_SET || type == ASSET_TYPE_XMODEL || type == ASSET_TYPE_PHYSPRESET;
	};
	int next = effect + 1;
	while ( next < m_listed && canBelongToEffect( m_zone.allAssets[next].type ) )
		++next;
	return next == m_listed || !IsEffect( next ) || m_isHidden[next];
}

bool EffectOrder::IsEffect( int entry ) const
{
	return m_zone.allAssets[entry].type == ASSET_TYPE_FX && !IsStub( m_zone.allAssets[entry] );
}

// An asset stands directly behind everything that was loaded for it. So when something else stands between an effect and its user, the effect
// was already there
bool EffectOrder::IsLoadedBy( int effect, int user )
{
	if ( user >= m_listed )
		return true;	// the asset list does not show when the user was loaded
	if ( IsMap( m_zone.allAssets[user] ) )
		return true;	// for a map the linker also loads things that nothing in the fastfile explains
	const auto broughtBy = [&]( int entry )
	{
		const ZoneAsset &asset = m_zone.allAssets[entry];
		return &BroughtBy( asset.type, DB_GetXAssetHeaderName( asset.type, &asset.header ) );
	};
	std::vector< const Brought * > loaders{ broughtBy( user ) };
	for ( int entry = user - 1; entry > effect; --entry )
	{
		const ZoneAsset &asset = m_zone.allAssets[entry];
		const auto hasBrought = [&]( const Brought *loader ) { return loader->IsPossible( entry, asset.type ); };
		if ( m_isHidden[entry] )
			loaders.push_back( broughtBy( entry ) );	// together with everything that it loads
		else if ( !IsStub( asset ) && std::none_of( loaders.begin(), loaders.end(), hasBrought ) )
			return false;
	}
	return user > effect;
}

bool EffectOrder::IsHidden( int effect, int root )
{
	if ( !m_isHidden[effect] )
		return false;
	for ( int entry = effect + 1; entry <= root; ++entry )
	{
		switch ( m_zone.allAssets[entry].type )
		{
		case ASSET_TYPE_FX:
			if ( IsEffect( entry ) && FindOrder( Load( entry, effect ) ) )
				return true;
			break;
		case ASSET_TYPE_XMODEL:
		case ASSET_TYPE_PHYSPRESET:
		case ASSET_TYPE_MATERIAL:
		case ASSET_TYPE_TECHNIQUE_SET:
			break;
		default:
			return false;
		}
	}
	return false;
}

int EffectOrder::Resolve( int first, int root )
{
	if ( IsEffect( root ) )
	{
		for ( int begin = first; begin <= root; ++begin )
		{
			// the entries before must have come along with something that has a line of its own
			if ( begin > first && NeedsUser( m_zone.allAssets[begin - 1] ) )
				continue;
			if ( begin < root && IsEffect( begin ) && m_isHidden[begin] )
				continue;	// it has a line of its own
			if ( FindOrder( Load( root, begin ) ) )
			{
				Accept( Load( root, begin ) );
				first = begin;
				break;
			}
		}
	}

	// an effect stands behind the effects that it uses, so one that has no order yet was loaded by something else
	for ( int effect = root - 1; effect >= first; --effect )
	{
		if ( IsEffect( effect ) && !m_orders.contains( effect ) )
			Accept( Load( effect, BeginOf( effect, first ) ) );
	}
	return first;
}

// Where the linker began to load an effect that was not used by another effect. The asset list does not show that, but the things in front
// of the effect that it uses are probably there because of it
int EffectOrder::BeginOf( int effect, int first )
{
	const Brought &brought = BroughtBy( ASSET_TYPE_FX, m_zone.allAssets[effect].header.fx->name );
	int begin = effect;
	for ( int entry = effect - 1; entry >= first; --entry )
	{
		const XAssetType type = m_zone.allAssets[entry].type;
		if ( !brought.IsPossible( entry, type ) && !m_isHidden[entry] )
			break;
		if ( FindOrder( Load( effect, entry ) ) )
			begin = entry;
	}
	return begin;
}

const std::vector< EffectOrder::Step > *EffectOrder::FindOrder( const Load &load )
{
	const auto [found, isNew] = m_found.try_emplace( load );
	if ( isNew && m_depth < MAX_DEPTH )
	{
		++m_depth;
		found->second = Search( *this, load, false ).TakeOrder();
		if ( !found->second )
			found->second = Search( *this, load, true ).TakeOrder();
		--m_depth;
	}
	return found->second ? &*found->second : nullptr;
}

void EffectOrder::Accept( const Load &load )
{
	const std::vector< Step > *steps = FindOrder( load );
	if ( !steps || !m_orders.emplace( load.first, *steps ).second )
		return;
	for ( const Step &step : *steps )
	{
		for ( const Load &used : step.loads )
			Accept( used );
	}
}

std::vector< EffectElement > EffectOrder::Elements( int effect ) const
{
	const FxEffectDef &def = *m_zone.allAssets[effect].header.fx;
	std::vector< EffectElement > elements;
	const auto order = m_orders.find( effect );
	if ( order == m_orders.end() )
	{
		for ( int i = 0; i < def.elemDefCountLooping + def.elemDefCountOneShot; ++i )
			elements.push_back( EffectElement{ i, {}, {} } );
		return elements;
	}
	for ( const Step &step : order->second )
	{
		EffectElement &element = elements.emplace_back( EffectElement{ step.elem, {}, {} } );
		if ( step.hiddenImpact >= 0 )
			element.hiddenImpact = WithoutStubMark( m_zone.allAssets[step.hiddenImpact].header.fx->name );
		if ( step.emission >= 0 && !def.elemDefs[step.elem].effectEmitted.name )
			element.hiddenEmission = WithoutStubMark( m_zone.allAssets[step.emission].header.fx->name );
	}
	return elements;
}

// -1 when the asset list does not have it
int EffectOrder::ListPlace( XAssetType type, std::string_view name ) const
{
	const auto place = m_listPlace[type].find( AssetKey( WithoutStubMark( name ) ) );
	return place == m_listPlace[type].end() ? -1 : place->second;
}

std::vector< AssetName > EffectOrder::UsesOf( int asset ) const
{
	std::vector< AssetName > uses = AssetsUsedByName( m_zone, m_index, m_zone.allAssets[asset] );
	for ( int used : m_zone.allAssets[asset].uses )
	{
		const ZoneAsset &entry = m_zone.allAssets[used];
		uses.push_back( AssetName{ entry.type, DB_GetXAssetHeaderName( entry.type, &entry.header ) } );
	}
	return uses;
}

const EffectOrder::Brought &EffectOrder::BroughtBy( XAssetType type, std::string_view name )
{
	const auto [found, isNew] = m_brought.try_emplace( { type, AssetKey( WithoutStubMark( name ) ) } );
	Brought &brought = found->second;
	if ( !isNew )
		return brought;

	std::set< int > visited;
	std::vector< AssetName > open{ AssetName{ type, std::string( name ) } };
	auto openAll = [&]( std::vector< AssetName > &&uses ) { open.insert( open.end(), uses.begin(), uses.end() ); };
	while ( !open.empty() )
	{
		const AssetName cur = std::move( open.back() );
		open.pop_back();
		if ( cur.type == ASSET_TYPE_PHYSPRESET )
			continue;	// the physics of a model are not listed
		if ( const int place = ListPlace( cur.type, cur.name ); place >= 0 )
			brought.entries.insert( place );
		const int asset = m_index.Find( cur.type, cur.name );
		if ( asset >= 0 )
		{
			if ( visited.insert( asset ).second )
				openAll( UsesOf( asset ) );
		}
		else if ( cur.type == ASSET_TYPE_XMODEL )
		{
			brought.anyTechniqueSet = true;
		}
		else if ( cur.type == ASSET_TYPE_MATERIAL )
		{
			const std::string techniqueSet = m_foreignTechniqueSet( WithoutStubMark( cur.name ) );
			if ( techniqueSet.empty() )
				brought.anyTechniqueSet = true;
			else
				openAll( TechniqueSetsOfMaterial( techniqueSet ) );
		}
	}
	return brought;
}

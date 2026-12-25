/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "dump/fx_element_text.h"
#include "dump/fx_element_graphs.h"
#include "dump/fx_linker_samples.h"
#include "dump/text_format.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>

namespace fx_text
{

using namespace dump_text;

namespace
{
	/*
	Flags of the file format that the linker does not store, but turns into other values.
	*/
	enum EditorFlag
	{
		ED_LOOPING				= 0x00000001,
		ED_RANDOM_COLOR			= 0x00000002,
		ED_RANDOM_ALPHA			= 0x00000004,
		ED_RANDOM_SIZE_0		= 0x00000008,
		ED_RANDOM_SIZE_1		= 0x00000010,
		ED_RANDOM_SCALE			= 0x00000020,
		ED_RANDOM_ROTATION		= 0x00000040,
		ED_COLOR_TIMES_ALPHA	= 0x00000080,
		ED_RANDOM_VELOCITY_0	= 0x00000100,
		ED_RANDOM_VELOCITY_1	= 0x00000200,
		ED_BACK_COMPATIBLE		= 0x00000400,
		ED_WORLD_VELOCITY_0		= 0x00000800,
		ED_WORLD_VELOCITY_1		= 0x00001000,
		ED_PLAY_ON_TOUCH		= 0x00002000,
		ED_PLAY_ON_DEATH		= 0x00004000,
		ED_PLAY_ON_RUN			= 0x00008000,
		ED_BOUNDING_SPHERE		= 0x00010000,
		ED_USE_ITEM_CLIP		= 0x00020000
	};

	enum ElementFlag
	{
		SPAWN_OFFSET_MASK		= 0x00000030,
		RUN_MASK				= 0x000000C0,
		RUN_RELATIVE_TO_OFFSET	= 0x000000C0,
		HAS_VELOCITY_LOCAL		= 0x01000000,		// the linker sets these three
		HAS_VELOCITY_WORLD		= 0x02000000,
		HAS_GRAVITY				= 0x04000000,
		USE_MODEL_PHYSICS		= 0x08000000
	};

	struct FlagName
	{
		const char *name;
		int mask;
		int value;
	};

	/*
	All flags are listed in the order in which the effects editor writes them.
	*/
	constexpr FlagName EDITOR_FLAGS[] =
	{
		{ "looping",				ED_LOOPING,				ED_LOOPING },
		{ "useRandColor",			ED_RANDOM_COLOR,		ED_RANDOM_COLOR },
		{ "useRandAlpha",			ED_RANDOM_ALPHA,		ED_RANDOM_ALPHA },
		{ "useRandSize0",			ED_RANDOM_SIZE_0,		ED_RANDOM_SIZE_0 },
		{ "useRandSize1",			ED_RANDOM_SIZE_1,		ED_RANDOM_SIZE_1 },
		{ "useRandScale",			ED_RANDOM_SCALE,		ED_RANDOM_SCALE },
		{ "useRandRotDelta",		ED_RANDOM_ROTATION,		ED_RANDOM_ROTATION },
		{ "modColorByAlpha",		ED_COLOR_TIMES_ALPHA,	ED_COLOR_TIMES_ALPHA },
		{ "useRandVel0",			ED_RANDOM_VELOCITY_0,	ED_RANDOM_VELOCITY_0 },
		{ "useRandVel1",			ED_RANDOM_VELOCITY_1,	ED_RANDOM_VELOCITY_1 },
		{ "useBackCompatVel",		ED_BACK_COMPATIBLE,		ED_BACK_COMPATIBLE },
		{ "absVel0",				ED_WORLD_VELOCITY_0,	ED_WORLD_VELOCITY_0 },
		{ "absVel1",				ED_WORLD_VELOCITY_1,	ED_WORLD_VELOCITY_1 },
		{ "playOnTouch",			ED_PLAY_ON_TOUCH,		ED_PLAY_ON_TOUCH },
		{ "playOnDeath",			ED_PLAY_ON_DEATH,		ED_PLAY_ON_DEATH },
		{ "playOnRun",				ED_PLAY_ON_RUN,			ED_PLAY_ON_RUN },
		{ "boundingSphere",			ED_BOUNDING_SPHERE,		ED_BOUNDING_SPHERE },
		{ "useItemClip",			ED_USE_ITEM_CLIP,		ED_USE_ITEM_CLIP }
	};

	constexpr FlagName ELEMENT_FLAGS[] =
	{
#ifdef GAME_COD5
		{ "isMatureContent",		static_cast< int >( 0x80000000 ), static_cast< int >( 0x80000000 ) },
#endif
		{ "spawnRelative",			0x00000002,				0x00000002 },
		{ "spawnFrustumCull",		0x00000004,				0x00000004 },
		{ "runnerUsesRandRot",		0x00000008,				0x00000008 },
		{ "spawnOffsetNone",		SPAWN_OFFSET_MASK,		0x00000000 },
		{ "spawnOffsetSphere",		SPAWN_OFFSET_MASK,		0x00000010 },
		{ "spawnOffsetCylinder",	SPAWN_OFFSET_MASK,		0x00000020 },
		{ "runRelToWorld",			RUN_MASK,				0x00000000 },
		{ "runRelToSpawn",			RUN_MASK,				0x00000040 },
		{ "runRelToEffect",			RUN_MASK,				0x00000080 },
		{ "runRelToOffset",			RUN_MASK,				RUN_RELATIVE_TO_OFFSET },
		{ "useCollision",			0x00000100,				0x00000100 },
		{ "dieOnTouch",				0x00000200,				0x00000200 },
		{ "drawPastFog",			0x00000400,				0x00000400 },
		{ "drawWithViewModel",		0x00000800,				0x00000800 },
		{ "blocksSight",			0x00001000,				0x00001000 },
		{ "modelUsesPhysics",		USE_MODEL_PHYSICS,		USE_MODEL_PHYSICS },
		{ "nonUniformScale",		0x10000000,				0x10000000 },
#ifdef GAME_COD5
		{ "flamechunk",				0x20000000,				0x20000000 },
		{ "hasReflection",			0x40000000,				0x40000000 },
#endif
	};

	constexpr FlagName ATLAS_FLAGS[] =
	{
		{ "startFixed",				0x03,					0x00 },
		{ "startRandom",			0x03,					0x01 },
		{ "startIndexed",			0x03,					0x02 },
		{ "playOverLife",			0x04,					0x04 },
		{ "loopOnlyNTimes",			0x08,					0x08 }
	};

	bool UsesMaterials( const FxElemDef &elem )
	{
		return elem.elemType <= FX_ELEM_TYPE_CLOUD || elem.elemType == FX_ELEM_TYPE_DECAL;
	}

	const char *TypeName( const FxElemDef &elem )
	{
		switch ( elem.elemType )
		{
		case FX_ELEM_TYPE_SPRITE_BILLBOARD:	return "billboardSprite";
		case FX_ELEM_TYPE_SPRITE_ORIENTED:	return "orientedSprite";
		case FX_ELEM_TYPE_TAIL:				return "tail";
#ifdef GAME_COD5
		case FX_ELEM_TYPE_LINE:				return "line";
#endif
		case FX_ELEM_TYPE_TRAIL:			return "trail";
		case FX_ELEM_TYPE_CLOUD:			return "cloud";
		case FX_ELEM_TYPE_MODEL:			return "model";
		case FX_ELEM_TYPE_OMNI_LIGHT:		return "light";
		case FX_ELEM_TYPE_SPOT_LIGHT:		return "spotLight";
		case FX_ELEM_TYPE_SOUND:			return "sound";
		case FX_ELEM_TYPE_DECAL:			return "decal";
		case FX_ELEM_TYPE_RUNNER:			return "runner";
		default:							return nullptr;
		}
	}

	/*
	The linker looks for another default material than the one that the file names.
	*/
	std::string_view MaterialName( const Material *material )
	{
		const std::string_view name = material ? WithoutStubMark( material->info.name ) : "";
		return name == "$default3d" ? "$default" : name;
	}

	/*
	A decal has one material for models and one for the world; the file names both without the folder.
	*/
	std::string_view WithoutDecalFolder( const Material *material, std::string_view folder )
	{
		std::string_view name = material ? WithoutStubMark( material->info.name ) : "";
		if ( StartsWithNoCase( name, folder ) )
			name.remove_prefix( folder.size() );
		return name == "$default3d" ? "$default" : name;
	}

	std::string_view DecalName( const FxElemMarkVisuals &visuals )
	{
		return WithoutDecalFolder( visuals.materials[0], "mc/" );
	}

	bool HasOneDecalName( const FxElemMarkVisuals &visuals )
	{
		const std::string_view name = DecalName( visuals );
		return visuals.materials[0] && visuals.materials[1] && EqualsNoCase( name, WithoutDecalFolder( visuals.materials[1], "wc/" ) );
	}

	std::vector< std::string_view > ListVisuals( const FxElemDef &elem )
	{
		std::vector< std::string_view > names;
		const FxElemVisuals *visuals = elem.visualCount > 1 ? elem.visuals.array : &elem.visuals.instance;
		for ( int i = 0; i < elem.visualCount && visuals; ++i )
		{
			switch ( elem.elemType )
			{
			case FX_ELEM_TYPE_DECAL:
				if ( elem.visuals.markArray )
					names.push_back( DecalName( elem.visuals.markArray[i] ) );
				break;
			case FX_ELEM_TYPE_MODEL:
				names.push_back( visuals[i].model ? WithoutStubMark( visuals[i].model->name ) : "" );
				break;
			case FX_ELEM_TYPE_RUNNER:
				names.push_back( WithoutStubMark( visuals[i].effectDef.name ) );
				break;
			case FX_ELEM_TYPE_SOUND:
				names.push_back( visuals[i].soundName ? visuals[i].soundName : "" );
				break;
			case FX_ELEM_TYPE_OMNI_LIGHT:
			case FX_ELEM_TYPE_SPOT_LIGHT:
				break;
			default:
				names.push_back( MaterialName( visuals[i].material ) );
				break;
			}
		}
		return names;
	}

	/*
	The number with at most so many digits that is next to a value.
	*/
	float RoundToDigits( double value, int digits )
	{
		char text[32];
		std::snprintf( text, sizeof( text ), "%.*g", digits, value );
		return std::strtof( text, nullptr );
	}

	constexpr int MAX_FLOAT_DIGITS = 9;

	/*
	The linker stores the box around the collision sphere.
	*/
	struct Sphere
	{
		float center[3];
		float radius;
	};

	std::optional< float > FindCenter( float low, float high, float radius )
	{
		for ( int digits = 1; digits <= MAX_FLOAT_DIGITS; ++digits )
		{
			const float center = RoundToDigits( ( static_cast< double >( low ) + high ) * 0.5, digits );
			if ( center - radius == low && center + radius == high )
				return center;
		}
		return std::nullopt;
	}

	std::optional< Sphere > FindSphere( const FxElemDef &elem )
	{
		for ( int digits = 1; digits <= MAX_FLOAT_DIGITS; ++digits )
		{
			for ( int side = 0; side < 3; ++side )
			{
				const float radius = RoundToDigits( ( static_cast< double >( elem.collMaxs[side] ) - elem.collMins[side] ) * 0.5, digits );
				Sphere sphere = { {}, radius };
				int found = 0;
				for ( int axis = 0; axis < 3; ++axis )
				{
					if ( const std::optional< float > center = FindCenter( elem.collMins[axis], elem.collMaxs[axis], radius ) )
					{
						sphere.center[axis] = *center;
						++found;
					}
				}
				if ( found == 3 )
					return sphere;
			}
		}
		return std::nullopt;
	}

	bool HasCollisionBox( const FxElemDef &elem )
	{
		for ( int axis = 0; axis < 3; ++axis )
		{
			if ( elem.collMins[axis] != 0.0f || elem.collMaxs[axis] != 0.0f )
				return true;
		}
		return false;
	}

	/*
	The linker makes a range of the elasticity that leaves 0 to 1 a little smaller. It calculates in double precision, so that 0.4 with
	0.6 already leaves the range.
	*/
	FxFloatRange BoundElasticity( FxFloatRange range )
	{
		constexpr float NUDGE = 0.0001f;
		if ( range.base < 0.0f || static_cast< double >( range.base ) + range.amplitude > 1.0 )
		{
			range.base = static_cast< float >( static_cast< double >( range.base ) + NUDGE );
			range.amplitude = static_cast< float >( static_cast< double >( range.amplitude ) - 2.0 * NUDGE );
		}
		return range;
	}

	bool IsSame( const FxFloatRange &a, const FxFloatRange &b )
	{
		return HasSameBits( a.base, b.base ) && HasSameBits( a.amplitude, b.amplitude );
	}

	/*
	Prefers the range before the linker changed it when that one has the shorter numbers.
	*/
	std::optional< FxFloatRange > FindElasticity( const FxFloatRange &stored )
	{
		constexpr double NUDGE = 0.0001;
		constexpr int MAX_SHORT_DIGITS = 6;
		for ( int digits = 1; digits <= MAX_SHORT_DIGITS; ++digits )
		{
			const FxFloatRange asStored = { RoundToDigits( stored.base, digits ), RoundToDigits( stored.amplitude, digits ) };
			const FxFloatRange unbounded = { RoundToDigits( stored.base - NUDGE, digits ), RoundToDigits( stored.amplitude + 2.0 * NUDGE, digits ) };
			for ( const FxFloatRange &range : { asStored, unbounded } )
			{
				if ( IsSame( BoundElasticity( range ), stored ) )
					return range;
			}
		}
		if ( IsSame( BoundElasticity( stored ), stored ) )
			return stored;
		return std::nullopt;
	}

	class ElementWriter
	{
	public:
		ElementWriter( const FxElemDef &elem, const fx_curve::ElementGraphs &graphs, const ElementSettings &settings, DumpContext &context, std::string &out );

		void Write();

	private:
		void Loss( std::string_view field, std::string_view reason ) const { m_context.Loss( "\"" + m_settings.name + "\" " + std::string( field ), reason ); }

		std::string Number( float value, const char *field ) const;
		void AddField( const char *field, const std::string &values );
		void AddNumber( const char *field, float value ) { AddField( field, Number( value, field ) ); }
		void AddInteger( const char *field, int value ) { AddField( field, std::to_string( value ) ); }
		void AddText( const char *field, std::string_view text ) { AddField( field, QuoteToken( text ) ); }
		void AddRange( const char *field, const FxFloatRange &range );
		void AddRange( const char *field, const FxIntRange &range );
		void AddScaledRange( const char *field, const FxFloatRange &range, float factor );
		template< size_t COUNT > void AddFlags( const char *field, int flags, const FlagName ( &names )[COUNT] );
		void AddGraph( const char *field, const fx_curve::Graph &graph );

		int EditorFlags() const;
		int StoredFlags() const;
		void CheckGraphs() const;
		void AddSpawn();
		void AddMotion();
		void AddAtlas();
		void AddGraphs();
		void AddLighting();
		void AddCollision();
		void AddPriority();
		void AddOtherEffects();
		void AddTrail();
		void AddTrailShape();
		void AddVisuals();

		const FxElemDef &m_elem;
		const ElementSettings &m_settings;
		DumpContext &m_context;
		std::string &m_out;
		const fx_curve::VelocityGraphs &m_velocity;
		const fx_curve::VisualGraphs &m_look;
	};

	ElementWriter::ElementWriter( const FxElemDef &elem, const fx_curve::ElementGraphs &graphs, const ElementSettings &settings, DumpContext &context, std::string &out )
		: m_elem( elem )
		, m_settings( settings )
		, m_context( context )
		, m_out( out )
		, m_velocity( graphs.velocity )
		, m_look( graphs.look )
	{
	}

	std::string ElementWriter::Number( float value, const char *field ) const
	{
		if ( !std::isfinite( value ) )
			Loss( field, "is not a number in the fastfile, 0 was written" );
		return FormatFloat( value );
	}

	void ElementWriter::AddField( const char *field, const std::string &values )
	{
		m_out += '\t';
		m_out += field;
		if ( !values.empty() )
			m_out += ' ';
		m_out += values;
		m_out += ";\n";
	}

	/*
	The linker makes all amplitudes positive.
	*/
	void ElementWriter::AddRange( const char *field, const FxFloatRange &range )
	{
		if ( range.amplitude < 0.0f )
			Loss( field, "has a negative second number in the fastfile, which linker_pc never stores" );
		AddField( field, Number( range.base, field ) + " " + Number( range.amplitude, field ) );
	}

	void ElementWriter::AddRange( const char *field, const FxIntRange &range )
	{
		if ( range.amplitude < 0 )
			Loss( field, "has a negative second number in the fastfile, which linker_pc never stores" );
		AddField( field, std::to_string( range.base ) + " " + std::to_string( range.amplitude ) );
	}

	void ElementWriter::AddScaledRange( const char *field, const FxFloatRange &range, float factor )
	{
		const auto scale = [factor]( float value ) { return value * factor; };
		bool isBaseExact = false, isAmplitudeExact = false;
		const std::string base = FormatScaledFloat( range.base, range.base / factor, scale, &isBaseExact );
		const std::string amplitude = FormatScaledFloat( range.amplitude, range.amplitude / factor, scale, &isAmplitudeExact );
		if ( !isBaseExact || !isAmplitudeExact )
			Loss( field, "no number gives exactly the stored value; the difference is in the last digit" );
		AddField( field, base + " " + amplitude );
	}

	template< size_t COUNT >
	void ElementWriter::AddFlags( const char *field, int flags, const FlagName ( &names )[COUNT] )
	{
		std::string list;
		int listed = 0;
		for ( const FlagName &flag : names )
		{
			if ( ( flags & flag.mask ) != flag.value )
				continue;
			list += list.empty() ? "" : " ";
			list += flag.name;
			listed |= flag.value;
		}
		if ( flags != listed )
			Loss( field, "the fastfile has flags that the file format does not know" );
		AddField( field, list );
	}

	void ElementWriter::AddGraph( const char *field, const fx_curve::Graph &graph )
	{
		m_out += '\t';
		m_out += field;
		m_out += ' ' + FormatFloat( graph.scale ) + "\n\t{\n";
		for ( const fx_curve::Curve &curve : graph.curve )
		{
			m_out += "\t\t{\n";
			for ( const fx_curve::Key &key : curve.keys )
			{
				m_out += "\t\t\t" + FormatFloat( key.time );
				for ( int dimension = 0; dimension < curve.dimensions; ++dimension )
					m_out += ' ' + FormatFloat( key.value[dimension] );
				m_out += '\n';
			}
			m_out += "\t\t}\n";
		}
		m_out += "\t};\n";
	}

	int ElementWriter::EditorFlags() const
	{
		const struct { bool isSet; int flag; } FLAGS[] =
		{
			{ m_settings.isLooping,					ED_LOOPING },
			{ m_look.color.isRandom,				ED_RANDOM_COLOR },
			{ m_look.alpha.isRandom,				ED_RANDOM_ALPHA },
			{ m_look.size[0].isRandom,				ED_RANDOM_SIZE_0 },
			{ m_look.size[1].isRandom,				ED_RANDOM_SIZE_1 },
			{ m_look.scale.isRandom,				ED_RANDOM_SCALE },
			{ m_look.rotation.isRandom,				ED_RANDOM_ROTATION },
			{ m_look.isColorTimesAlpha,				ED_COLOR_TIMES_ALPHA },
			{ m_velocity.graph[0].isRandom,			ED_RANDOM_VELOCITY_0 },
			{ m_velocity.graph[1].isRandom,			ED_RANDOM_VELOCITY_1 },
			{ m_velocity.isBackCompatible,			ED_BACK_COMPATIBLE },
			{ m_velocity.graph[0].isWorld,			ED_WORLD_VELOCITY_0 },
			{ m_velocity.graph[1].isWorld,			ED_WORLD_VELOCITY_1 },
			{ m_elem.effectOnImpact.name != nullptr,	ED_PLAY_ON_TOUCH },
			{ m_elem.effectOnDeath.name != nullptr,	ED_PLAY_ON_DEATH },
			{ m_elem.effectEmitted.name != nullptr,	ED_PLAY_ON_RUN },
			{ HasCollisionBox( m_elem ),			ED_BOUNDING_SPHERE },
			{ m_elem.useItemClip != 0,				ED_USE_ITEM_CLIP }
		};
		int flags = 0;
		for ( const auto &entry : FLAGS )
			flags |= entry.isSet ? entry.flag : 0;
		return flags;
	}

	/*
	The flags without those that the linker finds out itself.
	*/
	int ElementWriter::StoredFlags() const
	{
		const bool hasGravity = m_elem.gravity.base != 0.0f || m_elem.gravity.amplitude != 0.0f;
		if ( hasGravity != ( ( m_elem.flags & HAS_GRAVITY ) != 0 ) )
			Loss( "gravity", "the fastfile has a gravity, but says that there is none, or the other way round" );
		if ( ( m_elem.flags & ( RUN_MASK | SPAWN_OFFSET_MASK ) ) == RUN_RELATIVE_TO_OFFSET )
			Loss( "flags", "linker_pc refuses \"runRelToOffset\" together with \"spawnOffsetNone\"" );
		return m_elem.flags & ~( HAS_VELOCITY_LOCAL | HAS_VELOCITY_WORLD | HAS_GRAVITY );
	}

	/*
	The fastfile has no curves but samples of them, and the linker decides from the curves how many samples it takes.
	*/
	void ElementWriter::CheckGraphs() const
	{
		const fx_curve::SampleCheck velocity = fx_curve::CheckVelocity( m_elem, m_velocity ), look = fx_curve::CheckVisuals( m_elem, m_look );
		if ( !velocity.hasSamples || !velocity.hasFlags )
			Loss( "velocity graphs", "the speeds in the fastfile cannot come from curves" );
		if ( !look.hasSamples )
			Loss( "graphs for the look", "the values in the fastfile cannot come from curves" );
		if ( !velocity.hasCount )
			Loss( "velocity graphs", "the element moves the same way, but linker_pc will store its speeds at other times than the original" );
		if ( !look.hasCount )
			Loss( "graphs for the look", "the element looks the same, but linker_pc will store its colors and sizes at other times than the original" );
	}

	void ElementWriter::AddSpawn()
	{
		constexpr int ENDLESS = 0x7FFFFFFF;			// 0 in the file
		AddRange( "spawnRange", m_elem.spawnRange );
		AddRange( "fadeInRange", m_elem.fadeInRange );
		AddRange( "fadeOutRange", m_elem.fadeOutRange );
		AddNumber( "spawnFrustumCullRadius", m_elem.spawnFrustumCullRadius );

		// the line that is not used gets the numbers that the editor starts with
		if ( m_settings.isLooping )
		{
			const FxSpawnDefLooping &looping = m_elem.spawn.looping;
			if ( looping.intervalMsec <= 0 || looping.count == 0 )
				Loss( "spawnLooping", "linker_pc never stores this interval or number of repetitions" );
			AddField( "spawnLooping", std::to_string( looping.intervalMsec ) + " " + std::to_string( looping.count == ENDLESS ? 0 : looping.count ) );
			AddField( "spawnOneShot", "1 0" );
		}
		else
		{
			const FxIntRange &count = m_elem.spawn.oneShot.count;
			AddField( "spawnLooping", "200 0" );
			AddField( "spawnOneShot", std::to_string( count.base ) + " " + std::to_string( count.amplitude ) );
		}
		AddRange( "spawnDelayMsec", m_elem.spawnDelayMsec );
		AddRange( "lifeSpanMsec", m_elem.lifeSpanMsec );
		AddRange( "spawnOrgX", m_elem.spawnOrigin[0] );
		AddRange( "spawnOrgY", m_elem.spawnOrigin[1] );
		AddRange( "spawnOrgZ", m_elem.spawnOrigin[2] );
		AddRange( "spawnOffsetRadius", m_elem.spawnOffsetRadius );
		AddRange( "spawnOffsetHeight", m_elem.spawnOffsetHeight );
	}

	void ElementWriter::AddMotion()
	{
		constexpr float RADIANS = 0.017453292f;
		constexpr float RADIANS_PER_MSEC = RADIANS * 0.001f;
		constexpr float GRAVITY = 0.01f;			// the file has percent
		AddScaledRange( "spawnAnglePitch", m_elem.spawnAngles[0], RADIANS );
		AddScaledRange( "spawnAngleYaw", m_elem.spawnAngles[1], RADIANS );
		AddScaledRange( "spawnAngleRoll", m_elem.spawnAngles[2], RADIANS );
		AddScaledRange( "angleVelPitch", m_elem.angularVelocity[0], RADIANS_PER_MSEC );
		AddScaledRange( "angleVelYaw", m_elem.angularVelocity[1], RADIANS_PER_MSEC );
		AddScaledRange( "angleVelRoll", m_elem.angularVelocity[2], RADIANS_PER_MSEC );
		AddScaledRange( "initialRot", m_elem.initialRotation, RADIANS );
		AddScaledRange( "gravity", m_elem.gravity, GRAVITY );

		const std::optional< FxFloatRange > elasticity = FindElasticity( m_elem.reflectionFactor );
		if ( !elasticity )
			Loss( "elasticity", "linker_pc never stores this range" );
		AddRange( "elasticity", elasticity.value_or( m_elem.reflectionFactor ) );
#ifdef GAME_COD5
		AddNumber( "windinfluence", m_elem.windInfluence );
#endif
	}

	/*
	The linker takes the size of an atlas from the material. For elements without materials it drops all these values.
	*/
	void ElementWriter::AddAtlas()
	{
		const FxElemAtlas &atlas = m_elem.atlas;
		const bool isStored = UsesMaterials( m_elem ) && m_elem.visualCount > 0;
		const auto loopCount = static_cast< unsigned char >( atlas.loopCount - 1 );
		AddFlags( "atlasBehavior", atlas.behavior, ATLAS_FLAGS );
		AddInteger( "atlasIndex", atlas.index );
		AddInteger( "atlasFps", isStored ? atlas.fps : 1 );
		AddInteger( "atlasLoopCount", isStored ? loopCount : 0 );
		AddInteger( "atlasColIndexBits", 0 );
		AddInteger( "atlasRowIndexBits", 0 );
		AddInteger( "atlasEntryCount", 0 );
	}

	void ElementWriter::AddGraphs()
	{
		constexpr const char *VELOCITY[2][3] = { { "velGraph0X", "velGraph0Y", "velGraph0Z" }, { "velGraph1X", "velGraph1Y", "velGraph1Z" } };
		for ( int graph = 0; graph < 2; ++graph )
		{
			for ( int axis = 0; axis < 3; ++axis )
				AddGraph( VELOCITY[graph][axis], m_velocity.graph[graph].axis[axis] );
		}
		AddGraph( "rotGraph", m_look.rotation.graph );
		AddGraph( "sizeGraph0", m_look.size[0].graph );
		AddGraph( "sizeGraph1", m_look.size[1].graph );
		AddGraph( "scaleGraph", m_look.scale.graph );
		AddGraph( "colorGraph", m_look.color.graph );
		AddGraph( "alphaGraph", m_look.alpha.graph );
	}

	/*
	The linker stores the fraction in 255 steps and cuts off the rest.
	*/
	void ElementWriter::AddLighting()
	{
		constexpr int STEPS = 255;
		int stored = m_elem.lightingFrac;
		if ( stored != 0 && m_elem.elemType == FX_ELEM_TYPE_DECAL )
		{
			Loss( "lightingFrac", "linker_pc refuses decals with a lighting fraction, 0 was written" );
			stored = 0;
		}
		float fraction = stored == STEPS ? 1.0f : 0.0f;
		for ( int digits = 1; static_cast< int >( static_cast< double >( fraction ) * STEPS ) != stored; ++digits )
			fraction = RoundToDigits( ( stored + 0.5 ) / STEPS, digits );
		AddNumber( "lightingFrac", fraction );
	}

	void ElementWriter::AddCollision()
	{
		const std::optional< Sphere > sphere = FindSphere( m_elem );
		if ( !sphere )
		{
			Loss( "collRadius", "the collision box in the fastfile does not belong to a sphere" );
			AddField( "collOffset", "0 0 0" );
			AddField( "collRadius", "0" );
			return;
		}
		const float *center = sphere->center;
		AddField( "collOffset", Number( center[0], "collOffset" ) + " " + Number( center[1], "collOffset" ) + " " + Number( center[2], "collOffset" ) );
		AddNumber( "collRadius", sphere->radius );
	}

	void ElementWriter::AddPriority()
	{
#ifdef GAME_COD5
		AddInteger( "efPriority", m_settings.priority );
#endif
	}

	/*
	The priority belongs to the whole effect; the last one that the linker reads counts, also when it reads it from another effect that
	this file names. So it must follow the other effects of the last element.
	*/
	void ElementWriter::AddOtherEffects()
	{
		const char *onImpact = m_elem.effectOnImpact.name;
		const char *emitted = m_elem.effectEmitted.name;
		const std::string_view emission = emitted ? WithoutStubMark( emitted ) : m_settings.hiddenEmission;
		const bool isPriorityLast = m_settings.isLast && ( !emission.empty() || m_elem.elemType == FX_ELEM_TYPE_RUNNER );

		AddText( "fxOnImpact", onImpact ? WithoutStubMark( onImpact ) : m_settings.hiddenImpact );
		AddText( "fxOnDeath", WithoutStubMark( m_elem.effectOnDeath.name ) );
		AddInteger( "sortOrder", m_elem.sortOrder );
		if ( !isPriorityLast )
			AddPriority();
		AddText( "emission", emission );
		AddRange( "emitDist", m_elem.emitDist );
		AddRange( "emitDistVariance", m_elem.emitDistVariance );
		AddTrail();
		AddVisuals();
		if ( isPriorityLast )
			AddPriority();
	}

	void ElementWriter::AddTrail()
	{
		const FxTrailDef *trail = m_elem.elemType == FX_ELEM_TYPE_TRAIL ? m_elem.trailDef : nullptr;
		if ( !trail )
		{
			AddInteger( "trailSplitDist", 0 );
			AddInteger( "trailScrollTime", 0 );
			AddInteger( "trailRepeatDist", 0 );
			return;
		}
		bool isExact = false;
		const std::string scrollTime = FormatMilliseconds( trail->scrollTimeMsec, true, &isExact );
		if ( !isExact )
			Loss( "trailScrollTime", "no number of seconds gives exactly the stored milliseconds" );
		if ( trail->splitDist <= 0 || trail->repeatDist <= 0 )
			Loss( "trailSplitDist", "linker_pc refuses a trail with this distance" );
		AddInteger( "trailSplitDist", trail->splitDist );
		AddField( "trailScrollTime", scrollTime );
		AddInteger( "trailRepeatDist", trail->repeatDist );
		AddTrailShape();
	}

	/*
	The cross section of a trail. The linker stores points once for every side that uses them; the file has lines of points.
	*/
	void ElementWriter::AddTrailShape()
	{
		constexpr size_t MAX_POINTS = 64;
		constexpr size_t MAX_INDICES = 126;
		const FxTrailDef &trail = *m_elem.trailDef;
		const auto isSame = []( const FxTrailVertex &a, const FxTrailVertex &b )
		{
			return HasSameBits( a.pos[0], b.pos[0] ) && HasSameBits( a.pos[1], b.pos[1] ) && HasSameBits( a.texCoord, b.texCoord );
		};

		std::vector< const FxTrailVertex * > points;
		std::vector< size_t > indices;
		bool isValid = trail.verts && trail.inds && trail.indCount > 0 && trail.indCount % 2 == 0;
		for ( int i = 0; i + 1 < trail.indCount && isValid; i += 2 )
		{
			const int from = trail.inds[i], to = trail.inds[i + 1];
			isValid = from < trail.vertCount && to < trail.vertCount;
			if ( !isValid )
				break;
			if ( points.empty() || !isSame( *points.back(), trail.verts[from] ) )
				points.push_back( &trail.verts[from] );
			indices.push_back( points.size() - 1 );
			points.push_back( &trail.verts[to] );
			indices.push_back( points.size() - 1 );
		}
		if ( !isValid || points.size() > MAX_POINTS || indices.size() > MAX_INDICES )
			Loss( "trailDef", "linker_pc refuses the shape that the fastfile has" );

		m_out += "\ttrailDef\n\t{\n";
		for ( const FxTrailVertex *point : points )
			m_out += "\t\t" + Number( point->pos[0], "trailDef" ) + " " + Number( point->pos[1], "trailDef" ) + " " + Number( point->texCoord, "trailDef" ) + "\n";
		m_out += "\t} {\n";
		for ( const size_t index : indices )
			m_out += "\t\t" + std::to_string( index ) + "\n";
		m_out += "\t};\n";
	}

	void ElementWriter::AddVisuals()
	{
		if ( m_elem.elemType == FX_ELEM_TYPE_OMNI_LIGHT || m_elem.elemType == FX_ELEM_TYPE_SPOT_LIGHT )
		{
			AddField( TypeName( m_elem ), "" );
			return;
		}
		const std::vector< std::string_view > names = ListVisuals( m_elem );
		const bool isDecal = m_elem.elemType == FX_ELEM_TYPE_DECAL;
		if ( names.empty() && ( isDecal || m_elem.elemType == FX_ELEM_TYPE_RUNNER ) )
			Loss( TypeName( m_elem ), "linker_pc refuses this type without any material or effect" );
		for ( size_t i = 0; i < names.size() && isDecal; ++i )
		{
			if ( !HasOneDecalName( m_elem.visuals.markArray[i] ) )
				Loss( "decal", "the materials for models and for the world have different names, the one for models was written" );
		}
		m_out += '\t';
		m_out += TypeName( m_elem );
		m_out += "\n\t{\n";
		for ( const std::string_view name : names )
			m_out += "\t\t" + QuoteToken( name ) + "\n";
		m_out += "\t};\n";
	}

	void ElementWriter::Write()
	{
		m_out += "{\n";
		AddText( "name", m_settings.name );
		AddFlags( "editorFlags", EditorFlags(), EDITOR_FLAGS );
		AddFlags( "flags", StoredFlags(), ELEMENT_FLAGS );
		AddSpawn();
		AddMotion();
		AddAtlas();
		CheckGraphs();
		AddGraphs();
		AddLighting();
		AddCollision();
		AddOtherEffects();
		m_out += "}\n";
	}
}

std::string VisualName( const FxElemDef &elem )
{
	const std::vector< std::string_view > names = ListVisuals( elem );
	const std::string_view name = names.empty() ? std::string_view() : names[0];
	const size_t folder = name.find_last_of( '/' );
	const std::string_view file = folder == std::string_view::npos ? name : name.substr( folder + 1 );
	if ( !file.empty() )
		return std::string( file );
	const char *type = TypeName( elem );
	return type ? type : "";
}

bool IsTypeKnown( const FxElemDef &elem )
{
	return TypeName( elem ) != nullptr;
}

void AppendElement( const FxElemDef &elem, const fx_curve::ElementGraphs &graphs, const ElementSettings &settings, DumpContext &context, std::string &out )
{
	ElementWriter( elem, graphs, settings, context, out ).Write();
}

}

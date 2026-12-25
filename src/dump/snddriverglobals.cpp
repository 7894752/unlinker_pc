/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "core/dump.h"
#include "text_format.h"

#include <string>

#ifdef GAME_COD4

// has no data; the line in the zone list is enough
DUMP_ASSET( ASSET_TYPE_SNDDRIVER_GLOBALS, SndDriverGlobals )
{
	return true;
}

#else

/*
Settings that all sounds share: a table in soundaliases/globals for each kind. The fastfile has arrays of fixed sizes; entries without a name are
not in use.
*/
namespace
{
	std::string NumberCells( std::span< const float > numbers )
	{
		std::string cells;
		for ( const float number : numbers )
			cells += ',' + dump_text::FormatFloat( number );
		return cells;
	}

	std::string ReverbTable( std::span< const SndGlobalFloatTable > reverbs )
	{
		std::string table = "name,room,roomHF,roomRolloffFactor,decayTime,decayHFRatio,reflections,reflectionsDelay,reverb,reverbDelay,diffusion,density,HFReference\n";
		for ( const SndGlobalFloatTable &reverb : reverbs )
		{
			if ( reverb.name[0] )
				table.append( FixedText( reverb.name ) ).append( NumberCells( reverb.values ) ).append( "\n" );
		}
		return table;
	}

	std::string EffectTable( std::span< const SndGlobalPan > effects )
	{
		std::string table = "name,masterRingmod,reverbRingmod,masterLPRatio,masterLPDB,masterHPRatio,masterHPDB\n";
		for ( const SndGlobalPan &effect : effects )
		{
			if ( effect.name[0] )
				table.append( FixedText( effect.name ) ).append( NumberCells( effect.levels ) ).append( "\n" );
		}
		return table;
	}

	std::string BusTable( std::span< const SndGlobalIntTable > buses )
	{
		std::string table = "name,volumeMod,restricted,pausable,maxVoices,voiceLimitType,stopOnDeath,isMusic,category\n";
		for ( const SndGlobalIntTable &bus : buses )
		{
			if ( !bus.name[0] )
				continue;
			const auto &[maxVoices, restricted, pausable, stopOnDeath, isMusic, category, voiceLimitType] = bus.values;
			table.append( FixedText( bus.name ) ).append( "," ).append( dump_text::FormatFloat( bus.primaryValue ) );
			table.append( "," ).append( EnumName( { "unrestricted", "restricted" }, restricted ) );
			table.append( "," ).append( EnumName( { "nopause", "pause" }, pausable ) );
			table.append( "," ).append( std::to_string( maxVoices ) );
			table.append( "," ).append( EnumName( { "none", "oldest", "reject", "softest" }, voiceLimitType ) );
			table.append( "," ).append( EnumName( { "no", "yes" }, stopOnDeath ) );
			table.append( "," ).append( EnumName( { "no", "yes" }, isMusic ) );
			table.append( "," ).append( EnumName( { "sfx", "music", "voice" }, category ) );
			table += '\n';
		}
		return table;
	}

	/*
	A line has the x and y of eight points. The linker stops at the first point with the same x as the one before; it does not count it, but it keeps
	its y.
	*/
	std::string CurveTable( std::span< const SndCurveData > curves )
	{
		std::string table;
		for ( const SndCurveData &curve : curves )
		{
			if ( !curve.name[0] )
				continue;
			table += FixedText( curve.name );
			const std::span< const float[2] > points = UsedElements( curve.knots, curve.knotCount );
			for ( size_t i = 0; i < std::size( curve.knots ); ++i )
			{
				const float endPoint[2] = { i == points.size() && i > 0 ? points.back()[0] : 0.0f, i == points.size() ? curve.knots[i][1] : 0.0f };
				table += NumberCells( i < points.size() ? points[i] : endPoint );
			}
			table += '\n';
		}
		return table;
	}

	std::string SpeakerMapTable( std::span< const SndGlobalSpeakerMap > speakerMaps )
	{
		constexpr int SPEAKERS_IN_TABLE = 6;

		std::string table = "name,src_count,dst_count,src_channel,left,right,center,lfe,leftsurround,rightsurround\n";
		for ( const SndGlobalSpeakerMap &map : speakerMaps )
		{
			if ( !map.name[0] )
				continue;
			for ( const int channelCount : { 1, 2 } )
			{
				for ( const int speakerCount : { 2, SPEAKERS_IN_TABLE } )
				{
					const SndGlobalChannelMap &volumes = map.channelMaps[speakerCount == SPEAKERS_IN_TABLE][channelCount - 1];
					for ( int channel = 0; channel < channelCount; ++channel )
					{
						float speakers[SPEAKERS_IN_TABLE] = {};
						std::copy_n( volumes.matrix + channel * speakerCount, speakerCount, speakers );
						table.append( FixedText( map.name ) ).append( "," ).append( std::to_string( channelCount ) );
						table.append( "," ).append( std::to_string( speakerCount ) ).append( "," ).append( std::to_string( channel ) );
						table.append( NumberCells( speakers ) ).append( "\n" );
					}
				}
			}
		}
		return table;
	}
}

DUMP_ASSET( ASSET_TYPE_SNDDRIVER_GLOBALS, SndDriverGlobals )
{
	return context.WriteText( "soundaliases/globals/reverb.csv", ReverbTable( asset->volumes ) )
		&& context.WriteText( "soundaliases/globals/bus.csv", BusTable( asset->groups ) )
		&& context.WriteText( "soundaliases/globals/curves.csv", CurveTable( asset->curves ) )
		&& context.WriteText( "soundaliases/globals/speakermap.csv", SpeakerMapTable( asset->speakerMaps ) )
		&& context.WriteText( "soundaliases/globals/effects.csv", EffectTable( asset->pans ) );
}

#endif

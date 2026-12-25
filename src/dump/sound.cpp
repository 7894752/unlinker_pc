/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "binary_util.h"
#include "core/dump.h"
#include "core/text.h"
#include "text_format.h"

#include <algorithm>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

using dump_text::CsvCell;
using dump_text::FormatFloat;

namespace
{
	struct SoundTable
	{
		int place;		// of the first sound in the asset list
		std::vector< const snd_alias_list_t * > sounds;
		const SoundFile *silence;	// "null.wav", the file of all sounds without a sound
	};

	std::vector< SoundTable > g_tables;

	// flags of a sound
	enum : int
	{
		SOUND_LOOPING = 0x1,
		SOUND_MASTER = 0x2,
		SOUND_SLAVE = 0x4,
		SOUND_REVERB_SHIFT = 3,
		SOUND_RANDOM_LOOPING = 0x20,
		SOUND_TYPE_MASK = 3,
#ifdef GAME_COD4
		SOUND_TYPE_SHIFT = 6,
		SOUND_CHANNEL_SHIFT = 8,
#else
		SOUND_SPATIALIZED = 0x40,
		SOUND_REAL_DELAY = 0x80,
		SOUND_DISTANCE_LPF = 0x100,
		SOUND_MATURE_SHIFT = 9,
		SOUND_DOPPLER = 0x800,
		SOUND_IS_BIG = 0x1000,
		SOUND_TYPE_SHIFT = 13,
		SOUND_PRIORITY_SHIFT = 15,
		SOUND_BUS_SHIFT = 22,
		SOUND_MOVE_TYPE_SHIFT = 28,
#endif
	};

	/*
	A sound has only the numbers of its channel, bus, curves and speaker map. The names are in soundaliases/channels.def for Call of Duty 4 and in
	the driver globals for World at War. The game has both in code_post_gfx, a mod can bring its own ones.
	*/
	struct SettingNames
	{
#ifdef GAME_COD4
		std::vector< std::string > channels;
#else
		std::vector< std::string > buses;
		std::vector< std::string > curves;
		std::vector< std::string > speakerMaps;
#endif
	};

#ifdef GAME_COD4

	SettingNames ReadSettingNames( const DumpContext &context )
	{
		SettingNames names;
		ForEachLine( RawFileText( context, "soundaliases/channels.def" ), [&]( std::string_view line )
		{
			if ( !line.empty() && line[0] != '#' )
				names.channels.emplace_back( line.substr( 0, line.find( ',' ) ) );
		} );
		if ( names.channels.empty() )
		{
			names.channels = { "physics", "auto", "auto2", "autodog", "bulletimpact", "bulletwhizby", "element", "auto2d", "vehicle", "vehiclelimited",
				"menu", "body", "body2d", "reload", "reload2d", "item", "effects1", "effects2", "weapon", "weapon2d", "nonshock", "voice", "local",
				"local2", "ambient", "hurt", "player1", "player2", "music", "musicnopause", "mission", "announcer", "shellshock" };
		}
		return names;
	}

#else

	template< typename Setting, size_t COUNT >
	std::vector< std::string > NamesOf( const Setting ( &settings )[COUNT] )
	{
		std::vector< std::string > names;
		for ( const Setting &setting : settings )
			names.emplace_back( FixedText( setting.name ) );
		return names;
	}

	SettingNames ReadSettingNames( const DumpContext &context )
	{
		if ( const auto *globals = static_cast< const SndDriverGlobals * >( context.FindFirstAsset( ASSET_TYPE_SNDDRIVER_GLOBALS ) ) )
			return { NamesOf( globals->groups ), NamesOf( globals->curves ), NamesOf( globals->speakerMaps ) };

		return {
			{ "full_vol", "music", "ambience", "voice", "pis_1st", "pis_3rd", "smg_1st", "smg_3rd", "rfl_1st", "rfl_3rd", "decay", "projectile",
				"explosion", "vehicle", "character", "physics", "hvy_wpn", "ui", "dist_wpn", "dist_hmg", "banzai", "vehicle_mp", "reload" },
			{ "alloff", "allon", "curve0", "curve1", "curve2", "curve3", "curve4", "curve5", "default", "defaultmin", "log0", "log1", "log2", "log3",
				"rcurve0", "rcurve1", "rcurve2", "rcurve3", "rcurve4", "rcurve5", "rdefault", "real2" },
			{ "all_center", "amb_front", "amb_rear", "ambience", "announcer", "default", "music", "music_all", "music_fnt", "music_rear", "radio",
				"tewsnd", "wiz_left", "wiz_right", "wpn_all", "wpn_fnt", "wpn_rear" } };
	}

	uint32_t HashOfFileName( std::string_view name )
	{
		uint32_t hash = 5381;
		for ( const char c : ToLower( name ) )
			hash = hash * 65599 + c;
		return hash ? hash : 1;
	}

#endif

	std::string FileName( const SoundFile &file )
	{
		if ( file.type == SAT_LOADED )
			return std::string( AssetName( file.u.loadSnd ) );

#ifdef GAME_COD4
		const StreamFileNameRaw &stream = file.u.streamSnd.filename.info.raw;
#else
		const StreamFileName &stream = file.u.streamSnd.filename;
#endif
		const std::string folder( TextOrEmpty( stream.dir ) ), name( TextOrEmpty( stream.name ) );
		if ( folder.empty() )
			return name;
#ifdef GAME_COD5
		// the hash shows which slash stood in the table
		if ( const std::string path = folder + '\\' + name; HashOfFileName( path ) == stream.fileIndex )
			return path;
#endif
		return folder + '/' + name;
	}

	// Whether both tables could be one if they did not have two SoundFiles for silence
	bool HasOnlyOtherSilence( const SoundTable &table, const SoundTable &next )
	{
		return table.silence && next.silence && next.place == table.place + std::ssize( table.sounds )
			&& ToLower( table.sounds.back()->aliasName ) < ToLower( next.sounds.front()->aliasName );
	}

	/*
	The first silent sound of a table can come late. The sounds before it that share a SoundFile with those behind it belong to the same table,
	because no SoundFile is used by two tables.
	*/
	void MoveSharedSounds( SoundTable &table, SoundTable &next )
	{
		std::map< const SoundFile *, size_t > firstUses;
		size_t behindSilence = 0;
		for ( size_t i = 0; i < table.sounds.size(); ++i )
		{
			for ( const snd_alias_t &sound : Elements( table.sounds[i]->head, table.sounds[i]->count ) )
			{
				if ( sound.soundFile )
					firstUses.emplace( sound.soundFile, i );
				if ( sound.soundFile == table.silence )
					behindSilence = i + 1;
			}
		}

		size_t start = table.sounds.size();
		const auto include = [&]( const snd_alias_list_t &list )
		{
			for ( const snd_alias_t &sound : Elements( list.head, list.count ) )
			{
				if ( const auto use = firstUses.find( sound.soundFile ); use != firstUses.end() )
					start = std::min( start, use->second );
			}
		};
		for ( const snd_alias_list_t *list : next.sounds )
			include( *list );
		for ( size_t i = table.sounds.size(); i-- > start; )
			include( *table.sounds[i] );
		if ( start < behindSilence )
			return;
		next.place -= static_cast< int >( table.sounds.size() - start );
		next.sounds.insert( next.sounds.begin(), table.sounds.begin() + start, table.sounds.end() );
		table.sounds.resize( start );
	}

	/*
	All sounds of a table that name a file in the same way share one SoundFile. "a/b.wav" and "a\b.wav" are the same file, but linker_pc makes a
	SoundFile for each. Tables of World at War have both: for a name with _## the linker searches the numbered files and puts a / before them.
	*/
	std::string FileCell( const SoundFile &file, std::map< std::string, const SoundFile * > &loadedFiles )
	{
		std::string name = FileName( file );
		if ( file.type == SAT_LOADED )
		{
			while ( loadedFiles.try_emplace( name, &file ).first->second != &file && name.find( '/' ) != std::string::npos )
				name[name.rfind( '/' )] = '\\';
		}
		return CsvCell( name );
	}

	struct Row
	{
		const snd_alias_t &sound;
		size_t number;		// in the list of sounds with this name; 0 when there is only one
		std::string fileCell;
		const SettingNames &names;
		DumpContext &context;
	};

	struct Column
	{
		const char *title;
		std::string ( *cell )( const Row &row );
		const char *defaultCell = "";	// what the linker takes for an empty cell; the tables of the games leave these cells empty, too
	};

	template< auto FIELD >
	std::string Number( const Row &row )
	{
		if constexpr ( std::is_same_v< decltype( FIELD ), float snd_alias_t::* > )
			return FormatFloat( row.sound.*FIELD );
		else
			return std::to_string( row.sound.*FIELD );
	}

	template< auto FIELD >
	std::string Text( const Row &row )
	{
		return CsvCell( TextOrEmpty( row.sound.*FIELD ) );
	}

	template< int FLAG >
	std::string YesOrNo( const Row &row )
	{
		return row.sound.flags & FLAG ? "yes" : "no";
	}

	// The names of the bits that are set, with spaces between them
	std::string BitNames( std::initializer_list< const char * > names, int bits )
	{
		std::string text;
		for ( const char *name : names )
		{
			if ( bits & 1 )
				text.append( text.empty() ? "" : " " ).append( name );
			bits >>= 1;
		}
		return text;
	}

	std::string SettingName( const Row &row, const std::vector< std::string > &names, int number, const char *kind )
	{
		if ( number >= 0 && number < std::ssize( names ) && !names[number].empty() )
			return CsvCell( names[number] );
		row.context.Loss( row.sound.aliasName, std::string( "it uses " ) + kind + " number " + std::to_string( number )
			+ ", which the game does not have; the names of the mod are not in this fastfile" );
		return "";
	}

	std::string MasterOrSlave( const Row &row )
	{
		if ( row.sound.flags & SOUND_MASTER )
			return "master";
		return row.sound.flags & SOUND_SLAVE ? FormatFloat( row.sound.slavePercentage ) : "";
	}

	std::string Looping( const Row &row )
	{
		if ( row.sound.flags & SOUND_RANDOM_LOOPING )
			return "rlooping";
		return row.sound.flags & SOUND_LOOPING ? "looping" : "";
	}

	int FileTypeOf( const snd_alias_t &sound )
	{
		return sound.flags >> SOUND_TYPE_SHIFT & SOUND_TYPE_MASK;
	}

	std::string FileType( const Row &row )
	{
		switch ( FileTypeOf( row.sound ) )
		{
		case SAT_STREAMED:
			return "streamed";
		case SAT_PRIMED:
			return "primed";
		default:
			return "loaded";
		}
	}

#ifdef GAME_COD5

	template< auto FIELD >
	std::string Curve( const Row &row )
	{
		return SettingName( row, row.names.curves, row.sound.*FIELD, "curve" );
	}

	template< auto FIELD >
	std::string LimitType( const Row &row )
	{
		return EnumName( { "none", "oldest", "reject", "priority" }, row.sound.*FIELD );
	}

#endif

	constexpr Column COLUMNS[] =
	{
		{ "name", Text< &snd_alias_t::aliasName > },
		{ "sequence", []( const Row &row ) { return std::to_string( row.number ); }, "0" },
		{ "file", []( const Row &row ) { return row.fileCell; } },
		{ "vol_min", Number< &snd_alias_t::volMin > },
		{ "vol_max", Number< &snd_alias_t::volMax > },
		{ "pitch_min", Number< &snd_alias_t::pitchMin > },
		{ "pitch_max", Number< &snd_alias_t::pitchMax > },
		{ "dist_min", Number< &snd_alias_t::distMin > },
		{ "dist_max", Number< &snd_alias_t::distMax > },
#ifdef GAME_COD4
		{ "channel", []( const Row &row ) { return SettingName( row, row.names.channels, row.sound.flags >> SOUND_CHANNEL_SHIFT & 0x3f, "channel" ); } },
#else
		{ "dist_reverb_max", []( const Row &row ) { return row.sound.distReverbMax == row.sound.distMax ? "" : FormatFloat( row.sound.distReverbMax ); } },
		{ "limit_count", Number< &snd_alias_t::limitCount >, "0" },
		{ "limit_type", LimitType< &snd_alias_t::limitType >, "none" },
		{ "entity_limit_count", Number< &snd_alias_t::entityLimitCount >, "0" },
		{ "entity_limit_type", LimitType< &snd_alias_t::entityLimitType >, "none" },
		{ "bus", []( const Row &row ) { return SettingName( row, row.names.buses, row.sound.flags >> SOUND_BUS_SHIFT & 0x3f, "bus" ); } },
		{ "priority", []( const Row &row ) { return std::to_string( row.sound.flags >> SOUND_PRIORITY_SHIFT & 0x7f ); }, "0" },
		{ "spatialized", []( const Row &row ) { return std::string( row.sound.flags & SOUND_SPATIALIZED ? "3d" : "2d" ); } },
#endif
		{ "type", FileType },
		{ "probability", Number< &snd_alias_t::probability >, "1" },
		{ "loop", Looping },
		{ "masterslave", MasterOrSlave },
		{ "subtitle", Text< &snd_alias_t::subtitle > },
		{ "secondaryaliasname", Text< &snd_alias_t::secondaryAliasName > },
		{ "chainaliasname", Text< &snd_alias_t::chainAliasName > },
#ifdef GAME_COD4
		{ "volumefalloffcurve", []( const Row &row ) { const SndCurve *curve = row.sound.volumeFalloffCurve; return CsvCell( curve ? WithoutStubMark( curve->filename ) : "" ); } },
		{ "speakermap", []( const Row &row ) { const SpeakerMap *map = row.sound.speakerMap; return CsvCell( map && !map->isDefault ? TextOrEmpty( map->name ) : "" ); } },
#else
		{ "volumefalloffcurve", Curve< &snd_alias_t::volumeFalloffCurve >, "default" },
		{ "volume_min_falloff_curve", Curve< &snd_alias_t::volumeMinFalloffCurve >, "defaultmin" },
		{ "reverb_falloff_curve", Curve< &snd_alias_t::reverbFalloffCurve >, "default" },
		{ "reverb_min_falloff_curve", Curve< &snd_alias_t::reverbMinFalloffCurve >, "defaultmin" },
		{ "speakermap", []( const Row &row ) { return SettingName( row, row.names.speakerMaps, row.sound.speakerMap, "speaker map" ); }, "default" },
#endif
		{ "startdelay", Number< &snd_alias_t::startDelay >, "0" },
		{ "reverb", []( const Row &row ) { return BitNames( { "fulldrylevel", "nowetlevel" }, row.sound.flags >> SOUND_REVERB_SHIFT ); } },
		{ "lfe percentage", Number< &snd_alias_t::lfePercentage >, "0" },
		{ "center percentage", Number< &snd_alias_t::centerPercentage >, "0" },
#ifdef GAME_COD5
		{ "reverb_send", Number< &snd_alias_t::reverbSend >, "0.5" },
		{ "envelop_min", Number< &snd_alias_t::envelopMin >, "0" },
		{ "envelop_max", Number< &snd_alias_t::envelopMax >, "0" },
		{ "envelop percentage", Number< &snd_alias_t::envelopPercentage >, "0" },
		{ "occlusion_level", Number< &snd_alias_t::occlusionLevel >, "0.5" },
		{ "occlusion_wet_dry", Number< &snd_alias_t::occlusionWetDry >, "0.5" },
		{ "real_delay", YesOrNo< SOUND_REAL_DELAY >, "no" },
		{ "distance_lpf", YesOrNo< SOUND_DISTANCE_LPF >, "yes" },
		{ "doppler", YesOrNo< SOUND_DOPPLER >, "no" },
		{ "isbig", YesOrNo< SOUND_IS_BIG >, "no" },
		{ "mature", []( const Row &row ) { return EnumName( { "both", "yes", "no" }, row.sound.flags >> SOUND_MATURE_SHIFT & 3 ); }, "both" },
		{ "randomize_type", []( const Row &row ) { return BitNames( { "volume", "pitch", "variant" }, row.sound.randomizeType ); } },
		{ "move_type", []( const Row &row ) { return EnumName( { "none", "left_player", "right_player", "left_shot", "right_shot" }, row.sound.flags >> SOUND_MOVE_TYPE_SHIFT & 7 ); }, "none" },
		{ "move_time", Number< &snd_alias_t::moveTime >, "0" },
		{ "min_priority", Number< &snd_alias_t::minPriority >, "0" },
		{ "max_priority", Number< &snd_alias_t::maxPriority >, "0" },
		{ "min_priority_threshold", Number< &snd_alias_t::minPriorityThreshold >, "0" },
		{ "max_priority_threshold", Number< &snd_alias_t::maxPriorityThreshold >, "0" },
		{ "cyl_inner_radius", Number< &snd_alias_t::cylInnerRadius >, "0" },
		{ "cyl_outer_radius", Number< &snd_alias_t::cylOuterRadius >, "0" },
		{ "cyl_outer_level", Number< &snd_alias_t::cylOuterLevel >, "1" },
		{ "team_vol_mod", Number< &snd_alias_t::teamVolMod >, "1" },
		{ "team_pitch_mod", Number< &snd_alias_t::teamPitchMod >, "1" },
#endif
	};

	/*
	linker_pc skips a name that an earlier table has, too. By a fault, the sounds after it in the alphabet that name the same file get no SoundFile at
	all then. Nothing tells which file it was; the game plays nothing. The table gets null.wav instead. With --exact the same fault is made again: the
	sounds share a file with firstName, the first name of all earlier tables.
	*/
	std::string TableText( const SoundTable &table, const std::string &firstName, const SettingNames &names, DumpContext &context )
	{
		constexpr char LOST_FILE[] = "lost_file.wav";

		std::string text;
		for ( const Column &column : COLUMNS )
			text.append( text.empty() ? "" : "," ).append( column.title );
		text += '\n';

		const auto addRow = [&]( const snd_alias_t &sound, size_t number, const std::string &fileCell )
		{
			const Row row{ sound, number, fileCell, names, context };
			for ( const Column &column : COLUMNS )
			{
				const std::string cell = column.cell( row );
				text.append( &column == COLUMNS ? "" : "," ).append( cell == column.defaultCell ? "" : cell );
			}
			text += '\n';
		};

		std::map< std::string, const SoundFile * > loadedFiles;
		std::set< int > lostFileTypes;
		for ( const snd_alias_list_t *list : table.sounds )
		{
			size_t number = list->count > 1 ? 1 : 0;
			for ( const snd_alias_t &sound : Elements( list->head, list->count ) )
			{
				if ( sound.soundFile )
				{
					addRow( sound, number++, FileCell( *sound.soundFile, loadedFiles ) );
					continue;
				}
				context.Loss( sound.aliasName, "a fault of the linker removed the sound file, its name is not in the fastfile" );
				snd_alias_t other = sound;
				if ( !context.IsExact() || firstName.empty() || firstName >= ToLower( sound.aliasName ) )
				{
					other.flags = ( other.flags & ~( SOUND_TYPE_MASK << SOUND_TYPE_SHIFT ) ) | SAT_LOADED << SOUND_TYPE_SHIFT;
					addRow( other, number++, "null.wav" );
					continue;
				}
				if ( lostFileTypes.insert( FileTypeOf( sound ) ).second )
				{
					other.aliasName = firstName.c_str();
					addRow( other, lostFileTypes.size(), LOST_FILE );
				}
				addRow( sound, number++, LOST_FILE );
			}
		}
		return text;
	}

	template< typename Handler >
	void ForEachSound( Handler handleSound )
	{
		for ( const SoundTable &table : g_tables )
		{
			for ( const snd_alias_list_t *list : table.sounds )
			{
				for ( const snd_alias_t &sound : Elements( list->head, list->count ) )
					handleSound( sound );
			}
		}
	}

	// The streamed sounds are in the .iwd files of the game. The fastfile has only the beginning of the primed ones
	void AddStreamedFiles( DumpContext &context )
	{
		// one sample without a sound, 16 bits at 22050 Hz
		static constexpr unsigned char SILENCE[] =
		{
			'R', 'I', 'F', 'F', 38, 0, 0, 0, 'W', 'A', 'V', 'E',
			'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x22, 0x56, 0, 0, 0x44, 0xac, 0, 0, 2, 0, 16, 0,
			'd', 'a', 't', 'a', 2, 0, 0, 0, 0, 0
		};

		std::map< std::string, std::span< const unsigned char > > placeholders;
		ForEachSound( [&]( const snd_alias_t &sound )
		{
			if ( !sound.soundFile || sound.soundFile->type == SAT_LOADED )
				return;
			std::span< const unsigned char > &placeholder = placeholders[AssetKey( FileName( *sound.soundFile ) )];
			if ( placeholder.empty() )
				placeholder = SILENCE;
#ifdef GAME_COD5
			if ( const PrimedSound *primed = sound.soundFile->type == SAT_PRIMED ? sound.soundFile->u.streamSnd.primed : nullptr; primed && primed->size > 0 )
				placeholder = Elements( primed->buffer, primed->size );
#endif
		} );

		for ( const auto &[name, placeholder] : placeholders )
		{
			if ( !context.FindAsset( ASSET_TYPE_LOADED_SOUND, name ) )
				context.AddArchiveFile( "sound/" + name, placeholder.data(), placeholder.size() );
		}
	}

#ifdef GAME_COD4

	// How loud every channel of a sound is on every speaker, for stereo and for 5.1
	std::string SpeakerMapText( const SpeakerMap &map )
	{
		constexpr const char *SPEAKER_NAMES[] = { "LEFTSPEAKER", "RIGHTSPEAKER", "CENTERSPEAKER", "LFESPEAKER", "LEFTSURROUNDSPEAKER", "RIGHTSURROUNDSPEAKER" };

		std::string text = "SPKRMAP\n";
		const auto addSpeakers = [&]( const ChannelMap &volumes, int speakerCount, std::initializer_list< const char * > channelNames )
		{
			text += '\n';
			for ( int speaker = 0; speaker < speakerCount; ++speaker )
			{
				int channel = 0;
				for ( const char *channelName : channelNames )
				{
					text.append( channelName ).append( "\t\t" ).append( SPEAKER_NAMES[speaker] ).append( "\t\t" );
					text.append( FormatFloat( volumes.speakers[speaker].levels[channel++] ) ).append( "\n" );
				}
			}
		};
		addSpeakers( map.channelMaps[0][0], 2, { "MONOSOURCE" } );
		addSpeakers( map.channelMaps[1][0], 2, { "LEFTSOURCE", "RIGHTSOURCE" } );
		addSpeakers( map.channelMaps[0][1], 6, { "MONOSOURCE" } );
		addSpeakers( map.channelMaps[1][1], 6, { "LEFTSOURCE", "RIGHTSOURCE" } );
		return text;
	}

	// A speaker map is no asset of its own, only the sounds have it
	bool WriteSpeakerMaps( DumpContext &context )
	{
		std::set< const SpeakerMap * > maps;
		ForEachSound( [&]( const snd_alias_t &sound )
		{
			if ( sound.speakerMap && !sound.speakerMap->isDefault )
				maps.insert( sound.speakerMap );
		} );
		return std::ranges::all_of( maps, [&]( const SpeakerMap *map )
		{
			return context.WriteText( "soundaliases/" + std::string( TextOrEmpty( map->name ) ) + ".spkrmap", SpeakerMapText( *map ) );
		} );
	}

#endif
}

DUMP_ASSET( ASSET_TYPE_SOUND, snd_alias_list_t )
{
	context.SuppressDefaultCsv();

	const int place = context.AssetPlace();
	const SoundFile *silence = nullptr;
	for ( const snd_alias_t &sound : Elements( asset->head, asset->count ) )
	{
		if ( sound.soundFile && sound.soundFile->type == SAT_LOADED && EqualsNoCase( FileName( *sound.soundFile ), "null.wav" ) )
			silence = sound.soundFile;
	}

	// linker_pc adds the sounds of a table in the order of their names and makes one SoundFile for each file. A step back in the names or a
	// second SoundFile for silence is the start of the next table
	const auto isNextOf = [&]( const SoundTable &table )
	{
		return place == table.place + std::ssize( table.sounds ) && ToLower( table.sounds.back()->aliasName ) < ToLower( asset->aliasName )
			&& ( !silence || !table.silence || silence == table.silence );
	};
	if ( g_tables.empty() || !isNextOf( g_tables.back() ) )
		g_tables.push_back( { place } );

	SoundTable &table = g_tables.back();
	table.sounds.push_back( asset );
	if ( silence )
		table.silence = silence;
	return true;
}

DUMP_FLUSH( ASSET_TYPE_SOUND, Sounds )
{
	constexpr size_t MAX_ZONE_NAME = 40;	// the linker has room for 63 characters with "soundaliases/", a number and ".csv"

	const SettingNames names = ReadSettingNames( context );
	const std::string zoneName = std::string( context.ZoneName() ).substr( 0, MAX_ZONE_NAME );
	for ( size_t i = g_tables.size(); i-- > 1; )
	{
		if ( HasOnlyOtherSilence( g_tables[i - 1], g_tables[i] ) )
			MoveSharedSounds( g_tables[i - 1], g_tables[i] );
	}

	std::string firstName;	// of all tables before, in lower case
	int number = 0;
	for ( const SoundTable &table : g_tables )
	{
		std::string tableName;
		do
		{
			tableName = number > 0 ? zoneName + '_' + std::to_string( number ) : zoneName;
			++number;
		}
		while ( context.FindAsset( ASSET_TYPE_RAWFILE, "soundaliases/" + tableName + ".csv" ) );	// some maps have a table as a raw file, too

		if ( !context.WriteText( "soundaliases/" + tableName + ".csv", TableText( table, firstName, names, context ) ) )
			return false;
		if ( const std::string name = ToLower( table.sounds.front()->aliasName ); firstName.empty() || name < firstName )
			firstName = name;
		for ( const snd_alias_list_t *list : table.sounds )
		{
			for ( const snd_alias_t &sound : Elements( list->head, list->count ) )
			{
				if ( sound.soundFile )
					context.AddFailedLines( table.place, "sound/" + FileName( *sound.soundFile ) );
			}
		}
		// the empty fields are the two load specifications: without them linker_pc would take the next line for one
		context.AddZoneCsvAt( table.place, "sound", tableName + ",,," );
	}

	AddStreamedFiles( context );
#ifdef GAME_COD4
	return WriteSpeakerMaps( context );
#else
	return true;
#endif
}

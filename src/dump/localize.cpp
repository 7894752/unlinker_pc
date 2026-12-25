/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "core/dump.h"
#include "core/text.h"
#include "text_format.h"

#include <map>
#include <string>
#include <vector>

/*
linker_pc reads the text "REFERENCE" of the file mp.str as a string with the name "MP_REFERENCE". The strings of a file follow each other in the
fastfile, so all strings in a row with the same first word come from one file. When the same first word appears again later, there was another
file, for example mp_test.str next to mp.str; it gets all words as a name that its strings have in common.
*/
namespace
{
	struct StringFile
	{
		int place;		// of its first string in the asset list
		std::string_view prefix;
		std::vector< const LocalizeEntry * > strings;
	};

	// strings in a row with the same first word, in the order of the asset list
	std::vector< StringFile > g_runs;

	std::string_view FirstWord( std::string_view name )
	{
		return name.substr( 0, name.find( '_' ) );
	}

	std::string_view CommonWords( const StringFile &file )
	{
		std::string_view common = file.strings[0]->name;
		for ( const LocalizeEntry *string : file.strings )
		{
			while ( common.size() > file.prefix.size() && !std::string_view( string->name ).starts_with( std::string( common ) + '_' ) )
				common = common.substr( 0, common.rfind( '_' ) );
		}
		return common;
	}

	// Runs with different prefixes. Runs that cannot get different ones become one file
	std::vector< StringFile > FilesOfRuns()
	{
		constexpr size_t MAX_NAME_LENGTH = 42;		// the linker has room for 63 characters with "localizedstrings/" and ".str"

		std::map< std::string_view, int > runsWithPrefix;
		for ( const StringFile &run : g_runs )
			++runsWithPrefix[run.prefix];

		std::vector< StringFile > files;
		std::map< std::string_view, size_t > fileOfPrefix;
		for ( StringFile &run : g_runs )
		{
			if ( runsWithPrefix[run.prefix] > 1 )
			{
				const std::string_view common = CommonWords( run );
				if ( common.size() <= MAX_NAME_LENGTH && !fileOfPrefix.contains( common ) )
					run.prefix = common;
			}
			const auto [file, isNew] = fileOfPrefix.emplace( run.prefix, files.size() );
			if ( isNew )
				files.push_back( run );
			else
				files[file->second].strings.insert( files[file->second].strings.end(), run.strings.begin(), run.strings.end() );
		}
		return files;
	}

	std::string StringFileText( const StringFile &file )
	{
		std::string text =
			"VERSION             \"1\"\n"
			"CONFIG              \"StringEd.cfg\"\n"
			"FILENOTES           \"\"\n\n";
		for ( const LocalizeEntry *string : file.strings )
		{
			std::string_view reference = string->name;
			reference.remove_prefix( std::min( file.prefix.size() + 1, reference.size() ) );
			text.append( "REFERENCE           " ).append( reference ).append( "\nLANG_ENGLISH        \"" );
			for ( const char c : TextOrEmpty( string->value ) )
				text += c == '\n' ? std::string( "\\n" ) : std::string( 1, c );
			text += "\"\n\n";
		}
		return text + "ENDMARKER\n";
	}
}

DUMP_ASSET( ASSET_TYPE_LOCALIZE_ENTRY, LocalizeEntry )
{
	context.SuppressDefaultCsv();
	const std::string_view prefix = FirstWord( asset->name );
	if ( g_runs.empty() || g_runs.back().prefix != prefix )
		g_runs.push_back( { context.AssetPlace(), prefix, {} } );
	g_runs.back().strings.push_back( asset );
	return true;
}

DUMP_FLUSH( ASSET_TYPE_LOCALIZE_ENTRY, LocalizeEntry )
{
	for ( const StringFile &file : FilesOfRuns() )
	{
		// "_REFERENCE" comes from the file ".str". linker_pc stops at an empty name in the zone source, but not at a folder.
		const std::string name = file.prefix.empty() ? "/" : ToLower( file.prefix );
		if ( !context.WriteText( "localizedstrings/" + name + ".str", StringFileText( file ) ) )
			return false;
		context.AddZoneCsvAt( file.place, "localize", name );
	}
	return true;
}

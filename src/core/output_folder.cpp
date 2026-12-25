/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "output_folder.h"
#include "hash.h"
#include "text.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace
{
	// "nul.txt" opens the device as well
	bool IsDeviceName( std::string_view part )
	{
		const std::string stem = ToLower( part.substr( 0, part.find( '.' ) ) );
		if ( stem == "con" || stem == "prn" || stem == "aux" || stem == "nul" )
			return true;
		return stem.size() == 4 && ( stem.starts_with( "com" ) || stem.starts_with( "lpt" ) ) && stem[3] >= '1' && stem[3] <= '9';
	}

	// Brings a path into the form "a/b/c"; empty when it is absolute, leaves the folder or cannot be a file name on Windows
	std::string SafePath( std::string_view path )
	{
		if ( path.starts_with( '/' ) || path.starts_with( '\\' ) || path.ends_with( '/' ) || path.ends_with( '\\' ) )
			return {};
		std::string safe;
		for ( size_t pos = 0; pos < path.size(); )
		{
			const size_t end = std::min( path.find_first_of( "/\\", pos ), path.size() );
			std::string_view part = path.substr( pos, end - pos );
			pos = end + 1;
			if ( part.empty() )
				continue;
			// Windows leaves dots and spaces at the end of a name out; ".." would lead out of the folder
			part = part.substr( 0, part.find_last_not_of( ". " ) + 1 );
			if ( part.empty() || IsDeviceName( part ) )
				return {};
			for ( unsigned char c : part )
			{
				if ( c < ' ' || std::strchr( ":<>\"|?*", c ) )
					return {};
			}
			if ( !safe.empty() )
				safe += '/';
			safe += part;
		}
		return safe;
	}

	std::string ShownPath( std::filesystem::path path )
	{
		return NarrowText( path.make_preferred().native() );
	}

	std::string ReadFile( const std::filesystem::path &path )
	{
		std::error_code ec;
		const uintmax_t size = std::filesystem::file_size( path, ec );
		if ( ec )
			return {};
		std::string content( static_cast< size_t >( size ), '\0' );
		std::ifstream file( path, std::ios::binary );
		file.read( content.data(), static_cast< std::streamsize >( content.size() ) );
		content.resize( static_cast< size_t >( file.gcount() ) );
		return content;
	}

	bool FileHasContent( const std::filesystem::path &path, std::string_view content )
	{
		std::error_code ec;
		return std::filesystem::file_size( path, ec ) == content.size() && !ec && ReadFile( path ) == content;
	}

	bool MakeFolder( const std::filesystem::path &folder )
	{
		std::error_code ec;
		std::filesystem::create_directories( folder, ec );
		if ( ec || !std::filesystem::is_directory( folder, ec ) )
		{
			std::fprintf( stderr, "ERROR: cannot create the folder '%s'\n", ShownPath( folder ).c_str() );
			return false;
		}
		return true;
	}

	std::string SafePathOrError( std::string_view path )
	{
		std::string safe = SafePath( path );
		if ( safe.empty() )
			std::fprintf( stderr, "ERROR: refused unsafe output path '%.*s'\n", static_cast< int >( path.size() ), path.data() );
		return safe;
	}
}

OutputFolder::OutputFolder( const std::filesystem::path &root, bool overwrite )
	: m_root( std::filesystem::absolute( root ).lexically_normal() )
	, m_overwrite( overwrite )
{
}

bool OutputFolder::Create()
{
	return MakeFolder( m_root );
}

bool OutputFolder::Write( std::string_view path, const void *data, size_t size )
{
	const std::string safe = SafePathOrError( path );
	if ( safe.empty() )
		return false;

	const uint64_t content = HashBytes( data, size );
	const auto [earlier, isNew] = m_contentOfFile.emplace( ToLower( safe ), content );
	if ( !isNew )
	{
		if ( earlier->second != content )
			m_filesClashing.push_back( safe );
		return true;
	}

	const std::filesystem::path target = m_root / WideText( safe );
	std::error_code ec;
	if ( std::filesystem::exists( target, ec ) )
	{
		if ( FileHasContent( target, std::string_view( static_cast< const char * >( data ), size ) ) )
		{
			++m_filesUnchanged;
			return true;
		}
		if ( !m_overwrite && !m_standIns.contains( ToLower( safe ) ) )
		{
			m_filesKept.push_back( safe );
			return true;
		}
	}
	return Store( target, data, size );
}

bool OutputFolder::Update( std::string_view path, const std::function< std::string( std::string_view present ) > &update )
{
	const std::string safe = SafePathOrError( path );
	if ( safe.empty() )
		return false;
	const std::filesystem::path target = m_root / WideText( safe );
	const std::string present = ReadFile( target );
	const std::string content = update( present );
	m_contentOfFile[ToLower( safe )] = HashBytes( content.data(), content.size() );
	if ( content == present )
	{
		++m_filesUnchanged;
		return true;
	}
	return Store( target, content.data(), content.size() );
}

bool OutputFolder::WriteIfMissing( std::string_view path, const void *data, size_t size )
{
	const std::string safe = SafePathOrError( path );
	if ( safe.empty() )
		return false;
	const std::filesystem::path target = m_root / WideText( safe );
	std::error_code ec;
	if ( std::filesystem::exists( target, ec ) )
		return true;
	m_standIns.insert( ToLower( safe ) );
	return Store( target, data, size );
}

std::string OutputFolder::Read( std::string_view path ) const
{
	const std::string safe = SafePath( path );
	return safe.empty() ? std::string() : ReadFile( m_root / WideText( safe ) );
}

std::filesystem::path OutputFolder::FindRawFile( std::string_view path ) const
{
	const std::string safe = SafePath( path );
	std::error_code ec;
	for ( const char *folder : { "raw", "raw_shared", "devraw", "devraw_shared" } )
	{
		for ( const char *language : { "", "english" } )
		{
			const std::filesystem::path file = m_root / folder / language / WideText( safe );
			if ( !safe.empty() && std::filesystem::is_regular_file( file, ec ) )
				return file;
		}
	}
	return {};
}

std::string OutputFolder::ReadRawFile( std::string_view path ) const
{
	const std::filesystem::path file = FindRawFile( path );
	return file.empty() ? std::string() : ReadFile( file );
}

bool OutputFolder::Store( const std::filesystem::path &target, const void *data, size_t size )
{
	if ( m_madeFolders.insert( target.parent_path().native() ).second && !MakeFolder( target.parent_path() ) )
		return false;

	std::ofstream file( target, std::ios::binary | std::ios::trunc );
	file.write( static_cast< const char * >( data ), static_cast< std::streamsize >( size ) );
	file.close();
	if ( !file )
	{
		std::fprintf( stderr, "ERROR: cannot write '%s'\n", ShownPath( target ).c_str() );
		return false;
	}
	++m_filesWritten;
	m_bytesWritten += size;
	return true;
}

bool OutputFolder::WriteText( std::string_view path, std::string_view text )
{
	std::string crlf;
	crlf.reserve( text.size() + text.size() / 16 );
	for ( size_t i = 0; i < text.size(); ++i )
	{
		if ( text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n' )
			continue;
		if ( text[i] == '\r' || text[i] == '\n' )
			crlf += "\r\n";
		else
			crlf += text[i];
	}
	return Write( path, crlf.data(), crlf.size() );
}

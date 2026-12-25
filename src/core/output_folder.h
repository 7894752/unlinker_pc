/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef OUTPUT_FOLDER_H
#define OUTPUT_FOLDER_H

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

/*
Writes the files of a run. Names come from the fastfile, so a path that would leave the folder is refused. Files that are already there
stay untouched when their content differs, unless the user allowed to overwrite them.
*/
class OutputFolder
{
public:
	OutputFolder( const std::filesystem::path &root, bool overwrite );

	// makes the folder itself; false with a message when that is not possible
	bool Create();

	// path: relative to the folder, with forward slashes; false when the path is refused or the file cannot be written
	bool Write( std::string_view path, const void *data, size_t size );
	// the same for text, which gets CRLF line ends
	bool WriteText( std::string_view path, std::string_view text );
	// For an index that several fastfiles fill: update gets the present content, empty when there is no file yet, and returns the new one
	bool Update( std::string_view path, const std::function< std::string( std::string_view present ) > &update );
	// for a stand-in: writes nothing when there is a file already
	bool WriteIfMissing( std::string_view path, const void *data, size_t size );
	// content of a file that is already there, empty when there is none
	std::string Read( std::string_view path ) const;
	// Looks for a raw file that is already there, because another fastfile was unlinked into the folder before or because this is the folder of
	// a game with the mod tools. path: relative to raw, searched like the linker does it; the result is empty when there is no such file
	std::filesystem::path FindRawFile( std::string_view path ) const;
	std::string ReadRawFile( std::string_view path ) const;

	size_t FilesWritten() const { return m_filesWritten; }
	size_t FilesUnchanged() const { return m_filesUnchanged; }
	uint64_t BytesWritten() const { return m_bytesWritten; }

	// files of an earlier run that were kept, and files that two assets of this run want to fill differently
	const std::vector< std::string > &FilesKept() const { return m_filesKept; }
	const std::vector< std::string > &FilesClashing() const { return m_filesClashing; }

private:
	bool Store( const std::filesystem::path &target, const void *data, size_t size );

	std::filesystem::path m_root;
	bool m_overwrite;
	std::unordered_set< std::wstring > m_madeFolders;
	std::unordered_map< std::string, uint64_t > m_contentOfFile;	// files of this run, by lower case path
	std::unordered_set< std::string > m_standIns;					// files of this run that a real one may replace
	size_t m_filesWritten = 0;
	size_t m_filesUnchanged = 0;
	uint64_t m_bytesWritten = 0;
	std::vector< std::string > m_filesKept;
	std::vector< std::string > m_filesClashing;
};

#endif

/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "core/dump.h"
#include "text_format.h"

DUMP_ASSET( ASSET_TYPE_STRINGTABLE, StringTable )
{
	std::string text;
	int column = 0;
	for ( const char *value : Elements( asset->values, asset->columnCount * asset->rowCount ) )
	{
		const std::string_view cell = TextOrEmpty( value );
#ifdef GAME_COD4
		// the linker removes one of these
		if ( column > 0 && cell.starts_with( '\\' ) )
			text += '\\';
#endif
		text += dump_text::CsvCell( cell );
		++column;
		text += column == asset->columnCount ? "\r\n" : ",";
		column %= asset->columnCount;
	}
	// not as text, because a cell can contain line ends of its own
	return context.WriteData( asset->name, text.data(), text.size() );
}

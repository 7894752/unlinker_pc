/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "binary_util.h"
#include "menu_constants.h"
#include "menu_definition.h"
#include "menu_text.h"
#include "core/text.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

/*
A menu list (the lines "menufile,..." of a zone file) is one of two kinds of files:

	ui/main.menu		a menu file: it defines the menus itself
	ui/hud.txt			a load list: loadMenu { "ui/main.menu" } for each menu file

The linker refuses a menu that two files define. So a menu gets a file of its own unless there is exactly one menu file that defines it.
Then load lists name this file and menu files include it.
*/

namespace
{
	struct List
	{
		std::string_view name;
		std::vector< const menuDef_t * > menus;

		bool IsMenuFile() const { return name.find( ".menu" ) != std::string_view::npos; }
	};

	List ReadList( const MenuList &asset )
	{
		List list = { TextOrEmpty( asset.name ), {} };
		std::ranges::copy_if( Elements( asset.menus, asset.menuCount ), std::back_inserter( list.menus ), []( const menuDef_t *menu ) { return menu != nullptr; } );
		return list;
	}

	// What one line of a load list loads: a menu file of the fastfile, or the own file of a single menu
	struct Loaded
	{
		const List *menuFile;
		const menuDef_t *menu;
	};

	/*
	Knows which menus of the fastfile have a file of their own, and its name
	*/
	class MenuFiles
	{
	public:
		explicit MenuFiles( const DumpContext &context );

		bool HasOwnFile( const menuDef_t *menu ) const;
		std::string OwnFile( const menuDef_t *menu ) const;

		bool IsInList( const menuDef_t *menu ) const { return m_uses.contains( menu ); }
		bool IsInMenuFile( const menuDef_t *menu ) const { return IsInList( menu ) && m_uses.at( menu ).menuFiles > 0; }

		std::vector< Loaded > SplitLoadList( const List &loadList ) const;

	private:
		struct Use
		{
			const List *list = nullptr;		// the first load list with the menu, or else the first menu file
			int menuFiles = 0;				// the number of menu files with the menu
			bool isLoadedAlone = false;		// by a load list
		};

		const List *FindMenuFile( std::span< const menuDef_t *const > menus ) const;
		std::string FolderOf( const menuDef_t *menu ) const;

		std::vector< List > m_lists;
		std::set< std::string > m_listNames;
		std::map< const menuDef_t *, Use > m_uses;
		std::string m_usualFolder;
	};

	MenuFiles::MenuFiles( const DumpContext &context )
		: m_usualFolder( context.IsMpZone() ? "ui_mp/" : "ui/" )
	{
		for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_MENULIST ); ++i )
			m_lists.push_back( ReadList( *static_cast< const MenuList * >( context.AssetAt( ASSET_TYPE_MENULIST, i ) ) ) );

		for ( const List &list : m_lists )
		{
			m_listNames.insert( ToLower( list.name ) );
			for ( const menuDef_t *menu : list.menus )
			{
				Use &use = m_uses[menu];
				if ( !use.list || ( use.list->IsMenuFile() && !list.IsMenuFile() ) )
					use.list = &list;
				use.menuFiles += list.IsMenuFile();
			}
		}
		for ( const List &list : m_lists )
		{
			if ( list.IsMenuFile() )
				continue;
			for ( const Loaded &file : SplitLoadList( list ) )
				m_uses[file.menu].isLoadedAlone |= !file.menuFile;
		}
	}

	bool MenuFiles::HasOwnFile( const menuDef_t *menu ) const
	{
		const auto use = m_uses.find( menu );
		return use == m_uses.end() || use->second.isLoadedAlone || use->second.menuFiles != 1;
	}

	std::string MenuFiles::FolderOf( const menuDef_t *menu ) const
	{
		const auto use = m_uses.find( menu );
		const std::string_view list = use == m_uses.end() ? "" : use->second.list->name;
		const size_t slash = list.find_last_of( "/\\" );
		return slash == std::string_view::npos ? m_usualFolder : std::string( list.substr( 0, slash + 1 ) );
	}

	// The name of the menu, or a similar one when it cannot be the name of a file or belongs to a list already
	std::string MenuFiles::OwnFile( const menuDef_t *menu ) const
	{
		constexpr size_t MAX_PATH_LENGTH = 63;
		constexpr std::string_view NOT_IN_FILE_NAMES = "<>:\"/\\|?*";

		const std::string name = ToLower( AssetName( menu ) );
		std::string fileName = name;
		for ( char &c : fileName )
		{
			if ( static_cast< unsigned char >( c ) < ' ' || NOT_IN_FILE_NAMES.find( c ) != std::string_view::npos )
				c = '_';
		}
		std::string path = FolderOf( menu ) + fileName;
		const std::string normalPath = path + ".menu";
		if ( fileName == name && normalPath.size() <= MAX_PATH_LENGTH && !m_listNames.contains( ToLower( normalPath ) ) )
			return normalPath;

		char ending[16];
		std::snprintf( ending, sizeof( ending ), "_%08x.menu", HashAssetName( name ) );
		path.resize( std::min( path.size(), MAX_PATH_LENGTH - std::string_view( ending ).size() ) );
		return path + ending;
	}

	// A menu file that has exactly the first ones of the menus
	const List *MenuFiles::FindMenuFile( std::span< const menuDef_t *const > menus ) const
	{
		const auto found = std::ranges::find_if( m_lists, [&]( const List &list )
		{
			const size_t count = list.menus.size();
			return list.IsMenuFile() && count > 0 && count <= menus.size() && std::ranges::equal( list.menus, menus.first( count ) );
		} );
		return found == m_lists.end() ? nullptr : &*found;
	}

	std::vector< Loaded > MenuFiles::SplitLoadList( const List &loadList ) const
	{
		std::vector< Loaded > files;
		for ( std::span< const menuDef_t *const > menus = loadList.menus; !menus.empty(); )
		{
			const List *menuFile = FindMenuFile( menus );
			files.push_back( { menuFile, menus.front() } );
			menus = menus.subspan( menuFile ? menuFile->menus.size() : 1 );
		}
		return files;
	}

	const MenuFiles &FilesOf( const DumpContext &context )
	{
		static const MenuFiles files( context );
		return files;
	}

	void StartMenuFile( MenuWriter &out )
	{
		out.AddLine( "#include \"" + std::string( MENU_CONSTANTS_FILE ) + "\"" );
		out.AddLine( "" );
		out.Open();
	}

	// A menu of another fastfile: the linker only needs its name
	void WriteNameOnly( MenuWriter &out, const menuDef_t *menu )
	{
		out.Open( "menuDef" );
		out.Add( "name", MenuString( AssetName( menu ) ) );
		out.Close();
	}

	// The real file comes from the other fastfile and brings along everything that its menu needs
	bool WriteStandIn( DumpContext &context, const std::string &path, const menuDef_t *menu )
	{
		MenuWriter out;
		out.Open();
		WriteNameOnly( out, menu );
		out.Close();
		return context.WritePlaceholder( path, out.Text().data(), out.Text().size() );
	}

	bool WriteMenuFile( DumpContext &context, const List &menuFile )
	{
		const MenuFiles &files = FilesOf( context );
		MenuWriter out;
		StartMenuFile( out );
		bool isWritten = true;
		for ( const menuDef_t *menu : menuFile.menus )
		{
			if ( menu != menuFile.menus.front() )
				out.AddLine( "" );
			if ( files.HasOwnFile( menu ) )
			{
				const std::string path = files.OwnFile( menu );
				out.AddLine( "#include \"" + path + "\"" );
				isWritten &= !IsStandIn( menu ) || WriteStandIn( context, path, menu );
			}
			else if ( IsStandIn( menu ) )
				WriteNameOnly( out, menu );
			else
				isWritten &= WriteMenuDefinition( context, out, *menu );
		}
		out.Close();
		return context.WriteText( menuFile.name, out.Text() ) && isWritten;
	}

	bool WriteLoadList( DumpContext &context, const List &loadList )
	{
		const MenuFiles &files = FilesOf( context );
		MenuWriter out;
		out.Open();
		bool isWritten = true;
		for ( const auto &[menuFile, menu] : files.SplitLoadList( loadList ) )
		{
			std::string path( menuFile ? menuFile->name : files.OwnFile( menu ) );
			if ( !menuFile && IsStandIn( menu ) )
				isWritten &= WriteStandIn( context, path, menu );
			// "#include" turns the slashes around, and the linker compares the paths letter by letter
			if ( !menuFile && files.IsInMenuFile( menu ) )
				std::ranges::replace( path, '/', '\\' );
			out.AddLine( "loadMenu { \"" + path + "\" }" );
		}
		out.Close();
		return context.WriteText( loadList.name, out.Text() ) && isWritten;
	}

	bool WriteConstants( DumpContext &context )
	{
		const bool hasMenus = context.AssetCount( ASSET_TYPE_MENU ) + context.AssetCount( ASSET_TYPE_MENULIST ) > 0;
		return !hasMenus || context.WriteText( MENU_CONSTANTS_FILE, MenuConstantsText() );
	}
}

DUMP_ASSET( ASSET_TYPE_MENULIST, MenuList )
{
	const List list = ReadList( *asset );
	return list.IsMenuFile() ? WriteMenuFile( context, list ) : WriteLoadList( context, list );
}

DUMP_ASSET( ASSET_TYPE_MENU, menuDef_t )
{
	context.SuppressDefaultCsv();
	const MenuFiles &files = FilesOf( context );
	if ( !files.HasOwnFile( asset ) )
		return true;

	const std::string path = files.OwnFile( asset );
	if ( !files.IsInList( asset ) )
		context.AddZoneCsv( "menufile", path );
	MenuWriter out;
	StartMenuFile( out );
	const bool isWritten = WriteMenuDefinition( context, out, *asset );
	out.Close();
	return context.WriteText( path, out.Text() ) && isWritten;
}

DUMP_FLUSH( ASSET_TYPE_MENULIST, MenuListFlush )
{
	return WriteConstants( context );
}

DUMP_FLUSH( ASSET_TYPE_MENU, MenuFlush )
{
	return WriteConstants( context );
}

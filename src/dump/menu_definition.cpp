/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "menu_definition.h"
#include "asset_fields.h"
#include "binary_util.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <span>
#include <string>
#include <string_view>

/*
The settings stand in about the same order as in the menus of the games. For the linker the order of three of them matters: "type" and "dvar"
create the data that belong to the type that the item has at that moment, and "ownerdraw" changes the type.
*/

namespace
{
	bool IsOwnerDraw( const itemDef_s &item )
	{
		return item.type == ITEM_TYPE_OWNERDRAW;
	}

	void WriteItemType( MenuWriter &out, const itemDef_s &item )
	{
		if ( !IsOwnerDraw( item ) )
			out.AddConstant( "ownerdraw", OWNER_DRAWS, item.window.ownerDraw );
		const int type = IsOwnerDraw( item ) ? item.dataType : item.type;
		if ( type != ITEM_TYPE_TEXT || item.typeData.data )
			out.Add( "type", ITEM_TYPES.NameOf( type ) );
	}

	void WriteListBox( MenuWriter &out, const listBoxDef_s &list )
	{
		out.AddNumber( "elementwidth", list.elementWidth );
		out.AddNumber( "elementheight", list.elementHeight );
		out.AddConstant( "elementtype", LIST_ELEMENT_TYPES, list.elementStyle );

		const std::span< const columnInfo_s > columns = UsedElements( list.columnInfo, list.numColumns );
		if ( !columns.empty() )
			out.Add( "columns", std::to_string( columns.size() ) );
		for ( const columnInfo_s &column : columns )
		{
			out.Add( "", std::to_string( column.pos ) + " " + std::to_string( column.width ) + " " + std::to_string( column.maxChars ) + " "
				+ COLUMN_ALIGNMENTS.NameOf( column.alignment ) );
		}

		out.AddFlag( "notselectable", list.notselectable != 0 );
		out.AddFlag( "noscrollbars", list.noScrollBars != 0 );
		out.AddFlag( "usepaging", list.usePaging != 0 );
		out.AddColor( "selectBorder", list.selectBorder );
		out.AddColor( "disablecolor", list.disableColor );
		out.AddMaterial( "selectIcon", list.selectIcon );
#ifdef GAME_COD5
		out.AddColor( "focusColor", list.focusColor );
		out.AddMaterial( "backgroundItemListbox", list.backgroundItemListbox );
		out.AddMaterial( "highlightTexture", list.highlightTexture );
#endif
		out.AddScript( "doubleclick", list.doubleClick );
	}

	// The values that a dvar can have, each with its label
	void WriteChoices( MenuWriter &out, const multiDef_s &choices )
	{
		const bool areTexts = choices.strDef != 0;
		const size_t count = UsedElements( choices.dvarList, choices.count ).size();
		if ( count == 0 && !areTexts )
			return;
		out.Open( areTexts ? "dvarStrList" : "dvarFloatList" );
		for ( size_t i = 0; i < count; ++i )
		{
			// a comma keeps the two texts apart, but the linker accepts none in front of a number
			const std::string value = areTexts ? ", " + MenuString( TextOrEmpty( choices.dvarStr[i] ) ) : " " + MenuNumber( choices.dvarValue[i] );
			out.AddLine( MenuString( TextOrEmpty( choices.dvarList[i] ) ) + value + ";" );
		}
		out.Close();
	}

	// The types in which the player writes something
	bool IsTextField( int type )
	{
		return type == ITEM_TYPE_EDITFIELD || type == ITEM_TYPE_NUMERICFIELD || type == ITEM_TYPE_VALIDFILEFIELD || type == ITEM_TYPE_DECIMALFIELD
			|| type == ITEM_TYPE_UPREDITFIELD;
	}

	// The types with an editFieldDef_s
	bool HasEditField( int type )
	{
		return IsTextField( type ) || type == ITEM_TYPE_TEXT || type == ITEM_TYPE_SLIDER || type == ITEM_TYPE_YESNO || type == ITEM_TYPE_BIND;
	}

	void WriteEditField( MenuWriter &out, const itemDef_s &item, const editFieldDef_s &field )
	{
		constexpr int MAX_PAINT_CHARS_OF_TEXT_FIELD = 256;

		// "dvar" sets all three numbers to -1
		const float numbers[] = { field.defVal, field.minVal, field.maxVal };
		if ( item.dvar && std::ranges::any_of( numbers, []( float number ) { return number != -1.0f; } ) )
			out.Add( "dvarFloat", MenuString( item.dvar ) + " " + MenuNumbers( numbers ) );
		else
			out.AddString( "dvar", item.dvar );
		out.AddInteger( "maxChars", field.maxChars );
		out.AddFlag( "maxCharsGotoNext", field.maxCharsGotoNext != 0 );
		out.AddInteger( "maxPaintChars", field.maxPaintChars, IsTextField( item.type ) ? MAX_PAINT_CHARS_OF_TEXT_FIELD : 0 );
	}

	void WriteItemTypeData( MenuWriter &out, const itemDef_s &item )
	{
		// the fastfile has no data for an owner drawn item
		const bool hasData = !IsOwnerDraw( item ) && item.typeData.data;
		if ( hasData && HasEditField( item.type ) )
		{
			WriteEditField( out, item, *item.typeData.editField );
			return;
		}
		if ( hasData && item.type == ITEM_TYPE_LISTBOX )
			WriteListBox( out, *item.typeData.listBox );
		else if ( hasData && item.type == ITEM_TYPE_MULTI )
			WriteChoices( out, *item.typeData.multi );
		else if ( hasData && item.type == ITEM_TYPE_DVARENUM )
			out.AddString( "dvarEnumList", item.typeData.enumDvarName );
		out.AddString( "dvar", item.dvar );
		if ( IsOwnerDraw( item ) && ( item.window.ownerDraw != 0 || item.dataType != ITEM_TYPE_OWNERDRAW ) )
			out.Add( "ownerdraw", OWNER_DRAWS.NameOf( item.window.ownerDraw ) );
	}

	void WriteItemRect( MenuWriter &out, const itemDef_s &item )
	{
		out.AddRect( item.window.rectClient );
		out.AddExpression( "exp", "rect X", item.rectXExp );
		out.AddExpression( "exp", "rect Y", item.rectYExp );
		out.AddExpression( "exp", "rect W", item.rectWExp );
		out.AddExpression( "exp", "rect H", item.rectHExp );
	}

	// The linker reads at most 1020 characters in quotes. A longer text comes from a file
	bool NeedsTextFile( const itemDef_s &item )
	{
		constexpr size_t MAX_STRING_LENGTH = 1020;

		return TextOrEmpty( item.text ).size() > MAX_STRING_LENGTH;
	}

	std::string TextFile( const itemDef_s &item )
	{
		char path[32];
		std::snprintf( path, sizeof( path ), "ui/text/%08x.txt", HashAssetName( TextOrEmpty( item.text ) ) );
		return path;
	}

	void WriteItemText( MenuWriter &out, const itemDef_s &item )
	{
		constexpr int IS_SAVE_GAME_INFO = 1;
		constexpr int IS_CINEMATIC_SUBTITLE = 2;

		const bool isSubtitle = ( item.itemFlags & IS_CINEMATIC_SUBTITLE ) != 0;
		const bool isSaveGameInfo = ( item.itemFlags & IS_SAVE_GAME_INFO ) != 0;
		out.AddFlag( "textsavegame", isSaveGameInfo );
		out.AddFlag( "textcinematicsubtitle", isSubtitle );

		const std::string_view text = TextOrEmpty( item.text );
		const bool isTextOfFlag = isSubtitle ? text == "cinematicsubtitle" : isSaveGameInfo && text == "savegameinfo";
		if ( NeedsTextFile( item ) )
			out.Add( "textfile", MenuString( TextFile( item ) ) );
		else if ( !isTextOfFlag )
			out.AddString( "text", item.text );
		out.AddExpression( "exp", "text", item.textExp );

		out.AddConstant( "textfont", FONTS, item.fontEnum );
		out.AddConstant( "textstyle", TEXT_STYLES, item.textStyle );
		out.AddNumber( "textscale", item.textscale, 0.55f );
		out.AddConstant( "textalign", TEXT_ALIGNMENTS, item.textAlignMode );
		out.AddNumber( "textalignx", item.textalignx );
		out.AddNumber( "textaligny", item.textaligny );
		out.AddInteger( "align", item.alignment );
		out.AddFlag( "autowrapped", ( item.window.staticFlags & WINDOW_AUTOWRAPPED ) != 0 );
		out.AddFlag( "horizontalscroll", ( item.window.staticFlags & WINDOW_HORIZONTALSCROLL ) != 0 );
		out.AddInteger( "gamemsgwindowindex", item.gameMsgWindowIndex );
		out.AddConstant( "gamemsgwindowmode", MESSAGE_WINDOW_MODES, item.gameMsgWindowMode );
	}

	void WriteColors( MenuWriter &out, const windowDef_t &window )
	{
		if ( window.dynamicFlags[0] & WINDOW_FORECOLORSET )
			out.Add( "forecolor", MenuNumbers( window.foreColor ) );
		out.AddColor( "backcolor", window.backColor );
		out.AddColor( "bordercolor", window.borderColor );
		out.AddColor( "outlinecolor", window.outlineColor );
	}

	// Lists have the name of what they show, everything else a number
	void WriteFeeder( MenuWriter &out, const itemDef_s &item )
	{
		const bool isFeeder = item.special >= 0.0f && item.special < 256.0f && item.special == std::floor( item.special );
		if ( item.type == ITEM_TYPE_LISTBOX && isFeeder )
			out.AddConstant( "feeder", FEEDERS, static_cast< int >( item.special ) );
		else
			out.AddNumber( "special", item.special );
	}

	void WriteVisible( MenuWriter &out, const windowDef_t &window, const statement_s &expression )
	{
		if ( expression.numEntries > 0 )
			out.AddExpression( "visible", "when", expression );
		else
			out.Add( "visible", window.dynamicFlags[0] & WINDOW_VISIBLE ? "1" : "0" );
	}

	// All conditions of an item share one text
	void WriteDvarConditions( MenuWriter &out, const itemDef_s &item )
	{
		constexpr struct
		{
			int flag;
			const char *keyword;
		} CONDITIONS[] =
		{
			{ ITEM_DVAR_ENABLE, "enableDvar" },
			{ ITEM_DVAR_DISABLE, "disableDvar" },
			{ ITEM_DVAR_SHOW, "showDvar" },
			{ ITEM_DVAR_HIDE, "hideDvar" },
			{ ITEM_DVAR_FOCUS, "focusDvar" }
		};

		out.AddString( "dvarTest", item.dvarTest );
		for ( const auto &condition : CONDITIONS )
		{
			if ( item.dvarFlags & condition.flag )
				out.AddScript( condition.keyword, item.enableDvar );
		}
	}

	void WriteItem( MenuWriter &out, const itemDef_s &item )
	{
		out.Open( "itemDef" );
		out.AddString( "name", item.window.name );
		out.AddString( "group", item.window.group );
		WriteItemType( out, item );
		out.AddConstant( "style", WINDOW_STYLES, item.window.style );
		WriteItemRect( out, item );
		WriteFeeder( out, item );
		WriteItemTypeData( out, item );
		out.AddInteger( "ownerdrawFlag", item.window.ownerDrawFlags );
		WriteItemText( out, item );
		WriteColors( out, item.window );
		out.AddExpression( "exp", "forecolor A", item.forecolorAExp );
		out.AddMaterial( "background", item.window.background );
		out.AddExpression( "exp", "material", item.materialExp );
		out.AddConstant( "border", WINDOW_BORDERS, item.window.border );
		out.AddNumber( "bordersize", item.window.borderSize, 1.0f );
		WriteVisible( out, item.window, item.visibleExp );
		WriteDvarConditions( out, item );
		if ( const std::string_view sound = AssetName( item.focusSound ); !sound.empty() )
			out.Add( "focusSound", MenuString( sound ) );
		out.AddScript( "onFocus", item.onFocus );
		out.AddScript( "leaveFocus", item.leaveFocus );
		out.AddScript( "mouseEnter", item.mouseEnter );
		out.AddScript( "mouseExit", item.mouseExit );
		out.AddScript( "mouseEnterText", item.mouseEnterText );
		out.AddScript( "mouseExitText", item.mouseExitText );
		out.AddScript( "action", item.action );
		out.AddScript( "accept", item.onAccept );
#ifdef GAME_COD5
		out.AddScript( "onListboxSelectionChange", item.onListboxSelectionChange );
#endif
		out.AddKeys( item.onKey );
		out.AddFlag( "decoration", ( item.window.staticFlags & WINDOW_DECORATION ) != 0 );
		out.Close();
	}

	void WriteMenuFlags( MenuWriter &out, int flags )
	{
		out.AddFlag( "popup", ( flags & WINDOW_POPUP ) != 0 );
		out.AddFlag( "outOfBoundsClick", ( flags & WINDOW_OUTOFBOUNDSCLICK ) != 0 );
		out.AddFlag( "legacySplitScreenScale", ( flags & WINDOW_LEGACYSPLITSCREENSCALE ) != 0 );
		out.AddFlag( "hiddenDuringScope", ( flags & WINDOW_HIDDENDURINGSCOPE ) != 0 );
		out.AddFlag( "hiddenDuringFlashbang", ( flags & WINDOW_HIDDENDURINGFLASHBANG ) != 0 );
		out.AddFlag( "hiddenDuringUI", ( flags & WINDOW_HIDDENDURINGUI ) != 0 );
	}
}

bool WriteMenuDefinition( DumpContext &context, MenuWriter &out, const menuDef_t &menu )
{
	out.Open( "menuDef" );
	out.AddString( "name", menu.window.name );
	out.AddRect( menu.window.rect );
	out.AddExpression( "exp", "rect X", menu.rectXExp );
	out.AddExpression( "exp", "rect Y", menu.rectYExp );
	out.AddInteger( "fullScreen", menu.fullScreen );
	out.AddConstant( "style", WINDOW_STYLES, menu.window.style );
	WriteColors( out, menu.window );
	out.AddColor( "focuscolor", menu.focusColor );
	out.AddColor( "disablecolor", menu.disableColor );
	out.AddMaterial( "background", menu.window.background );
	out.AddConstant( "border", WINDOW_BORDERS, menu.window.border );
	out.AddNumber( "borderSize", menu.window.borderSize, 1.0f );
	out.AddConstant( "ownerdraw", OWNER_DRAWS, menu.window.ownerDraw );
	out.AddInteger( "ownerdrawFlag", menu.window.ownerDrawFlags );
	WriteVisible( out, menu.window, menu.visibleExp );
	WriteMenuFlags( out, menu.window.staticFlags );
	out.AddString( "soundLoop", menu.soundName );
	out.AddNumber( "fadeClamp", menu.fadeClamp );
	out.AddInteger( "fadeCycle", menu.fadeCycle );
	out.AddNumber( "fadeAmount", menu.fadeAmount );
	out.AddNumber( "fadeInAmount", menu.fadeInAmount );
	out.AddNumber( "blurWorld", menu.blurRadius );
	out.AddString( "allowedBinding", menu.allowedBinding );
	out.AddScript( "onOpen", menu.onOpen );
#ifdef GAME_COD5
	out.AddScript( "onFocus", menu.onFocus );
#endif
	out.AddScript( "onClose", menu.onClose );
	out.AddScript( "onESC", menu.onESC );
	out.AddKeys( menu.onKey );
	bool isWritten = true;
	for ( const itemDef_s *item : Elements( menu.items, menu.itemCount ) )
	{
		if ( !item )
			continue;
		out.AddLine( "" );
		WriteItem( out, *item );
		if ( NeedsTextFile( *item ) )
			isWritten &= context.WriteData( TextFile( *item ), item->text, TextOrEmpty( item->text ).size() );
	}
	out.Close();
	return isWritten;
}

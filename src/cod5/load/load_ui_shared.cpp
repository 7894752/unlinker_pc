/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_listBoxDef_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varlistBoxDef_t, sizeof( listBoxDef_s ) );
	varint = varlistBoxDef_t->startPos;
	Load_intArray( false, 1 );
	varint = varlistBoxDef_t->endPos;
	Load_intArray( false, 1 );
	varint = &varlistBoxDef_t->drawPadding;
	Load_int( false );
	varfloat = &varlistBoxDef_t->elementWidth;
	Load_float( false );
	varfloat = &varlistBoxDef_t->elementHeight;
	Load_float( false );
	varint = &varlistBoxDef_t->elementStyle;
	Load_int( false );
	varint = &varlistBoxDef_t->numColumns;
	Load_int( false );
	varcolumnInfo_t = varlistBoxDef_t->columnInfo;
	Load_columnInfo_tArray( false, 16 );
	varXString = &varlistBoxDef_t->doubleClick;
	Load_XString( false );
	varqboolean = &varlistBoxDef_t->notselectable;
	Load_qboolean( false );
	varqboolean = &varlistBoxDef_t->noScrollBars;
	Load_qboolean( false );
	varqboolean = &varlistBoxDef_t->usePaging;
	Load_qboolean( false );
	varvec4_t = &varlistBoxDef_t->selectBorder;
	Load_vec4_t( false );
	varvec4_t = &varlistBoxDef_t->disableColor;
	Load_vec4_t( false );
	varvec4_t = &varlistBoxDef_t->focusColor;
	Load_vec4_t( false );
	varMaterialHandle = &varlistBoxDef_t->selectIcon;
	Load_MaterialHandle( false );
	varMaterialHandle = &varlistBoxDef_t->backgroundItemListbox;
	Load_MaterialHandle( false );
	varMaterialHandle = &varlistBoxDef_t->highlightTexture;
	Load_MaterialHandle( false );
}

void Load_listBoxDef_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varlistBoxDef_ptr, sizeof( listBoxDef_s * ) );
	if ( *varlistBoxDef_ptr )
	{
		if ( DB_IsFollowingPtr( *varlistBoxDef_ptr ) )
		{
			*varlistBoxDef_ptr = AllocLoad_listBoxDef_t();
			DB_RegisterPointerTarget( *varlistBoxDef_ptr, "listBoxDef_t" );
			varlistBoxDef_t = *varlistBoxDef_ptr;
			Load_listBoxDef_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varlistBoxDef_ptr, "listBoxDef_t" );
		}
	}
}

void Load_editFieldDef_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, vareditFieldDef_t, sizeof( editFieldDef_s ) );
	varfloat = &vareditFieldDef_t->minVal;
	Load_float( false );
	varfloat = &vareditFieldDef_t->maxVal;
	Load_float( false );
	varfloat = &vareditFieldDef_t->defVal;
	Load_float( false );
	varfloat = &vareditFieldDef_t->range;
	Load_float( false );
	varint = &vareditFieldDef_t->maxChars;
	Load_int( false );
	varqboolean = &vareditFieldDef_t->maxCharsGotoNext;
	Load_qboolean( false );
	varint = &vareditFieldDef_t->maxPaintChars;
	Load_int( false );
	varint = &vareditFieldDef_t->paintOffset;
	Load_int( false );
}

void Load_editFieldDef_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, vareditFieldDef_ptr, sizeof( editFieldDef_s * ) );
	if ( *vareditFieldDef_ptr )
	{
		if ( DB_IsFollowingPtr( *vareditFieldDef_ptr ) )
		{
			*vareditFieldDef_ptr = AllocLoad_editFieldDef_t();
			DB_RegisterPointerTarget( *vareditFieldDef_ptr, "editFieldDef_t" );
			vareditFieldDef_t = *vareditFieldDef_ptr;
			Load_editFieldDef_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *vareditFieldDef_ptr, "editFieldDef_t" );
		}
	}
}

void Load_multiDef_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varmultiDef_t, sizeof( multiDef_s ) );
	varXString = varmultiDef_t->dvarList;
	Load_XStringArray( false, 32 );
	varXString = varmultiDef_t->dvarStr;
	Load_XStringArray( false, 32 );
	varfloat = varmultiDef_t->dvarValue;
	Load_floatArray( false, 32 );
	varint = &varmultiDef_t->count;
	Load_int( false );
	varqboolean = &varmultiDef_t->strDef;
	Load_qboolean( false );
}

void Load_multiDef_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varmultiDef_ptr, sizeof( multiDef_s * ) );
	if ( *varmultiDef_ptr )
	{
		if ( DB_IsFollowingPtr( *varmultiDef_ptr ) )
		{
			*varmultiDef_ptr = AllocLoad_multiDef_t();
			DB_RegisterPointerTarget( *varmultiDef_ptr, "multiDef_t" );
			varmultiDef_t = *varmultiDef_ptr;
			Load_multiDef_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varmultiDef_ptr, "multiDef_t" );
		}
	}
}

void Load_windowDef_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varwindowDef_t, sizeof( windowDef_t ) );
	varXString = &varwindowDef_t->name;
	Load_XString( false );
	varUiRectangle = &varwindowDef_t->rect;
	Load_UiRectangle( false );
	varUiRectangle = &varwindowDef_t->rectClient;
	Load_UiRectangle( false );
	varXString = &varwindowDef_t->group;
	Load_XString( false );
	varint = &varwindowDef_t->style;
	Load_int( false );
	varint = &varwindowDef_t->border;
	Load_int( false );
	varint = &varwindowDef_t->ownerDraw;
	Load_int( false );
	varint = &varwindowDef_t->ownerDrawFlags;
	Load_int( false );
	varfloat = &varwindowDef_t->borderSize;
	Load_float( false );
	varint = &varwindowDef_t->staticFlags;
	Load_int( false );
	varint = varwindowDef_t->dynamicFlags;
	Load_intArray( false, 1 );
	varint = &varwindowDef_t->nextTime;
	Load_int( false );
	varvec4_t = &varwindowDef_t->foreColor;
	Load_vec4_t( false );
	varvec4_t = &varwindowDef_t->backColor;
	Load_vec4_t( false );
	varvec4_t = &varwindowDef_t->borderColor;
	Load_vec4_t( false );
	varvec4_t = &varwindowDef_t->outlineColor;
	Load_vec4_t( false );
	varMaterialHandle = &varwindowDef_t->background;
	Load_MaterialHandle( false );
}

void Load_ItemKeyHandler( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varItemKeyHandler, sizeof( ItemKeyHandler ) );
	varint = &varItemKeyHandler->key;
	Load_int( false );
	varXString = &varItemKeyHandler->action;
	Load_XString( false );
	if ( varItemKeyHandler->next )
	{
		if ( DB_IsFollowingPtr( varItemKeyHandler->next ) )
		{
			varItemKeyHandler->next = AllocLoad_ItemKeyHandlerNext();
			DB_RegisterPointerTarget( varItemKeyHandler->next, "ItemKeyHandlerNext" );
			varItemKeyHandlerNext = varItemKeyHandler->next;
			Load_ItemKeyHandlerNext( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varItemKeyHandler->next, "ItemKeyHandlerNext" );
		}
	}
}

void Load_Window( bool atStreamStart )
{
	Load_Stream( atStreamStart, varWindow, sizeof( Window ) );
	varwindowDef_t = varWindow;
	Load_windowDef_t( false );
}

void Load_itemDefData_t( bool atStreamStart )
{
	if ( varitemDef_t->type == 6 )
	{
		varlistBoxDef_ptr = &varitemDefData_t->listBox;
		Load_listBoxDef_ptr( atStreamStart );
	}
	else if ( varitemDef_t->type == 4 || varitemDef_t->type == 9 || varitemDef_t->type == 16 || varitemDef_t->type == 18 || varitemDef_t->type == 11 || varitemDef_t->type == 14 || varitemDef_t->type == 10 || varitemDef_t->type == 0 || varitemDef_t->type == 17 )
	{
		vareditFieldDef_ptr = &varitemDefData_t->editField;
		Load_editFieldDef_ptr( atStreamStart );
	}
	else if ( varitemDef_t->type == 12 )
	{
		varmultiDef_ptr = &varitemDefData_t->multi;
		Load_multiDef_ptr( atStreamStart );
	}
	else if ( varitemDef_t->type == 13 )
	{
		varXString = &varitemDefData_t->enumDvarName;
		Load_XString( atStreamStart );
	}
	else if ( varitemDefData_t->data )
		DB_MarkUndefinedBytes( varitemDefData_t, sizeof( *varitemDefData_t ) );
}

void Load_itemDef_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varitemDef_t, sizeof( itemDef_t ) );
	varWindow = &varitemDef_t->window;
	Load_Window( false );
	varUiRectangle = varitemDef_t->textRect;
	Load_UiRectangleArray( false, 1 );
	varint = &varitemDef_t->type;
	Load_int( false );
	varint = &varitemDef_t->dataType;
	Load_int( false );
	varint = &varitemDef_t->alignment;
	Load_int( false );
	varint = &varitemDef_t->fontEnum;
	Load_int( false );
	varint = &varitemDef_t->textAlignMode;
	Load_int( false );
	varfloat = &varitemDef_t->textalignx;
	Load_float( false );
	varfloat = &varitemDef_t->textaligny;
	Load_float( false );
	varfloat = &varitemDef_t->textscale;
	Load_float( false );
	varint = &varitemDef_t->textStyle;
	Load_int( false );
	varint = &varitemDef_t->gameMsgWindowIndex;
	Load_int( false );
	varint = &varitemDef_t->gameMsgWindowMode;
	Load_int( false );
	varXString = &varitemDef_t->text;
	Load_XString( false );
	varint = &varitemDef_t->itemFlags;
	Load_int( false );
	varXString = &varitemDef_t->mouseEnterText;
	Load_XString( false );
	varXString = &varitemDef_t->mouseExitText;
	Load_XString( false );
	varXString = &varitemDef_t->mouseEnter;
	Load_XString( false );
	varXString = &varitemDef_t->mouseExit;
	Load_XString( false );
	varXString = &varitemDef_t->action;
	Load_XString( false );
	varXString = &varitemDef_t->onAccept;
	Load_XString( false );
	varXString = &varitemDef_t->onFocus;
	Load_XString( false );
	varXString = &varitemDef_t->leaveFocus;
	Load_XString( false );
	varXString = &varitemDef_t->dvar;
	Load_XString( false );
	varXString = &varitemDef_t->dvarTest;
	Load_XString( false );
	varXString = &varitemDef_t->onListboxSelectionChange;
	Load_XString( false );
	if ( varitemDef_t->onKey )
	{
		if ( DB_IsFollowingPtr( varitemDef_t->onKey ) )
		{
			varitemDef_t->onKey = AllocLoad_ItemKeyHandler();
			DB_RegisterPointerTarget( varitemDef_t->onKey, "ItemKeyHandler" );
			varItemKeyHandler = varitemDef_t->onKey;
			Load_ItemKeyHandler( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varitemDef_t->onKey, "ItemKeyHandler" );
		}
	}
	varXString = &varitemDef_t->enableDvar;
	Load_XString( false );
	varint = &varitemDef_t->dvarFlags;
	Load_int( false );
	varsnd_alias_list_ptr = &varitemDef_t->focusSound;
	Load_snd_alias_list_ptr( false );
	varfloat = &varitemDef_t->special;
	Load_float( false );
	varint = varitemDef_t->cursorPos;
	Load_intArray( false, 1 );
	varitemDefData_t = &varitemDef_t->typeData;
	Load_itemDefData_t( false );
	varint = &varitemDef_t->imageTrack;
	Load_int( false );
	varstatement = &varitemDef_t->visibleExp;
	Load_statement( false );
	varstatement = &varitemDef_t->textExp;
	Load_statement( false );
	varstatement = &varitemDef_t->materialExp;
	Load_statement( false );
	varstatement = &varitemDef_t->rectXExp;
	Load_statement( false );
	varstatement = &varitemDef_t->rectYExp;
	Load_statement( false );
	varstatement = &varitemDef_t->rectWExp;
	Load_statement( false );
	varstatement = &varitemDef_t->rectHExp;
	Load_statement( false );
	varstatement = &varitemDef_t->forecolorAExp;
	Load_statement( false );
	DB_MarkUndefinedBytes( &varitemDef_t->parent, sizeof( varitemDef_t->parent ) );
}

void Load_itemDef_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varitemDef_ptr, sizeof( itemDef_t * ) );
	if ( *varitemDef_ptr )
	{
		if ( DB_IsFollowingPtr( *varitemDef_ptr ) )
		{
			*varitemDef_ptr = AllocLoad_itemDef_t();
			DB_RegisterPointerTarget( *varitemDef_ptr, "itemDef_t" );
			varitemDef_t = *varitemDef_ptr;
			Load_itemDef_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varitemDef_ptr, "itemDef_t" );
		}
	}
}

void Load_itemDef_ptrArray( bool atStreamStart, int count )
{
	itemDef_t * *var;
	int i;
	Load_StreamArray( atStreamStart, varitemDef_ptr, count, sizeof( itemDef_t * ) );
	var = varitemDef_ptr;
	for ( i = 0; i < count; ++i )
	{
		varitemDef_ptr = var;
		Load_itemDef_ptr( false );
		++var;
	}
}

void Load_menuDef_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_MENU, varmenuDef_t );
	Load_Stream( atStreamStart, varmenuDef_t, sizeof( menuDef_t ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varWindow = &varmenuDef_t->window;
	Load_Window( false );
	varXString = &varmenuDef_t->font;
	Load_XString( false );
	varqboolean = &varmenuDef_t->fullScreen;
	Load_qboolean( false );
	varint = &varmenuDef_t->itemCount;
	Load_int( false );
	varint = &varmenuDef_t->fontIndex;
	Load_int( false );
	varint = varmenuDef_t->cursorItem;
	Load_intArray( false, 1 );
	varint = &varmenuDef_t->fadeCycle;
	Load_int( false );
	varfloat = &varmenuDef_t->fadeClamp;
	Load_float( false );
	varfloat = &varmenuDef_t->fadeAmount;
	Load_float( false );
	varfloat = &varmenuDef_t->fadeInAmount;
	Load_float( false );
	varfloat = &varmenuDef_t->blurRadius;
	Load_float( false );
	varXString = &varmenuDef_t->onOpen;
	Load_XString( false );
	varXString = &varmenuDef_t->onFocus;
	Load_XString( false );
	varXString = &varmenuDef_t->onClose;
	Load_XString( false );
	varXString = &varmenuDef_t->onESC;
	Load_XString( false );
	if ( varmenuDef_t->onKey )
	{
		if ( DB_IsFollowingPtr( varmenuDef_t->onKey ) )
		{
			varmenuDef_t->onKey = AllocLoad_ItemKeyHandler();
			DB_RegisterPointerTarget( varmenuDef_t->onKey, "ItemKeyHandler" );
			varItemKeyHandler = varmenuDef_t->onKey;
			Load_ItemKeyHandler( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varmenuDef_t->onKey, "ItemKeyHandler" );
		}
	}
	varstatement = &varmenuDef_t->visibleExp;
	Load_statement( false );
	varXString = &varmenuDef_t->allowedBinding;
	Load_XString( false );
	varXString = &varmenuDef_t->soundName;
	Load_XString( false );
	varint = &varmenuDef_t->imageTrack;
	Load_int( false );
	varvec4_t = &varmenuDef_t->focusColor;
	Load_vec4_t( false );
	varvec4_t = &varmenuDef_t->disableColor;
	Load_vec4_t( false );
	varstatement = &varmenuDef_t->rectXExp;
	Load_statement( false );
	varstatement = &varmenuDef_t->rectYExp;
	Load_statement( false );
	if ( varmenuDef_t->items )
	{
		if ( DB_IsFollowingPtr( varmenuDef_t->items ) )
		{
			varmenuDef_t->items = AllocLoad_itemDef_ptr();
			DB_RegisterPointerTarget( varmenuDef_t->items, "itemDef_ptr" );
			varitemDef_ptr = varmenuDef_t->items;
			Load_itemDef_ptrArray( true, varmenuDef_t->itemCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varmenuDef_t->items, "itemDef_ptr", varmenuDef_t->itemCount );
		}
	}
	else if ( varmenuDef_t->itemCount )
	{
		DB_Fail( "menuDef_t->items is missing" );
	}
	DB_PopStreamPos();
}

void Load_menuDef_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varmenuDef_ptr, sizeof( menuDef_t * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varmenuDef_ptr )
	{
		if ( DB_IsFollowingPtr( *varmenuDef_ptr ) || DB_IsInsertedPtr( *varmenuDef_ptr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varmenuDef_ptr );
			*varmenuDef_ptr = AllocLoad_menuDef_t();
			varmenuDef_t = *varmenuDef_ptr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varmenuDef_ptr ) );
				DB_RegisterAliasSlot( insertSlot, "menuDef_t" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varmenuDef_ptr ) ), "menuDef_t" );
			}
			Load_menuDef_t( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varmenuDef_ptr, "menuDef_t" );
		}
	}
	DB_PopStreamPos();
}

void Load_menuDef_ptrArray( bool atStreamStart, int count )
{
	menuDef_t * *var;
	int i;
	Load_StreamArray( atStreamStart, varmenuDef_ptr, count, sizeof( menuDef_t * ) );
	var = varmenuDef_ptr;
	for ( i = 0; i < count; ++i )
	{
		varmenuDef_ptr = var;
		Load_menuDef_ptr( false );
		++var;
	}
}

void Load_MenuList( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_MENULIST, varMenuList );
	Load_Stream( atStreamStart, varMenuList, sizeof( MenuList ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varMenuList->name;
	Load_XString( false );
	varint = &varMenuList->menuCount;
	Load_int( false );
	if ( varMenuList->menus )
	{
		if ( DB_IsFollowingPtr( varMenuList->menus ) )
		{
			varMenuList->menus = AllocLoad_menuDef_ptr();
			DB_RegisterPointerTarget( varMenuList->menus, "menuDef_ptr" );
			varmenuDef_ptr = varMenuList->menus;
			Load_menuDef_ptrArray( true, varMenuList->menuCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varMenuList->menus, "menuDef_ptr", varMenuList->menuCount );
		}
	}
	else if ( varMenuList->menuCount )
	{
		DB_Fail( "MenuList->menus is missing" );
	}
	DB_PopStreamPos();
}

void Load_MenuListPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMenuListPtr, sizeof( MenuList * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varMenuListPtr )
	{
		if ( DB_IsFollowingPtr( *varMenuListPtr ) || DB_IsInsertedPtr( *varMenuListPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varMenuListPtr );
			*varMenuListPtr = AllocLoad_MenuList();
			varMenuList = *varMenuListPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varMenuListPtr ) );
				DB_RegisterAliasSlot( insertSlot, "MenuList" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varMenuListPtr ) ), "MenuList" );
			}
			Load_MenuList( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varMenuListPtr, "MenuList" );
		}
	}
	DB_PopStreamPos();
}

void Load_columnInfo_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varcolumnInfo_t, sizeof( columnInfo_s ) );
	varint = &varcolumnInfo_t->pos;
	Load_int( false );
	varint = &varcolumnInfo_t->width;
	Load_int( false );
	varint = &varcolumnInfo_t->maxChars;
	Load_int( false );
	varint = &varcolumnInfo_t->alignment;
	Load_int( false );
}

void Load_columnInfo_tArray( bool atStreamStart, int count )
{
	columnInfo_s *var;
	int i;
	Load_StreamArray( atStreamStart, varcolumnInfo_t, count, sizeof( columnInfo_s ) );
	var = varcolumnInfo_t;
	for ( i = 0; i < count; ++i )
	{
		varcolumnInfo_t = var;
		Load_columnInfo_t( false );
		++var;
	}
}

void Load_rectDef_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varrectDef_t, sizeof( rectDef_s ) );
	varfloat = &varrectDef_t->x;
	Load_float( false );
	varfloat = &varrectDef_t->y;
	Load_float( false );
	varfloat = &varrectDef_t->w;
	Load_float( false );
	varfloat = &varrectDef_t->h;
	Load_float( false );
	varint = &varrectDef_t->horzAlign;
	Load_int( false );
	varint = &varrectDef_t->vertAlign;
	Load_int( false );
}

void Load_UiRectangle( bool atStreamStart )
{
	Load_Stream( atStreamStart, varUiRectangle, sizeof( UiRectangle ) );
	varrectDef_t = varUiRectangle;
	Load_rectDef_t( false );
}

void Load_UiRectangleArray( bool atStreamStart, int count )
{
	UiRectangle *var;
	int i;
	Load_StreamArray( atStreamStart, varUiRectangle, count, sizeof( UiRectangle ) );
	var = varUiRectangle;
	for ( i = 0; i < count; ++i )
	{
		varUiRectangle = var;
		Load_UiRectangle( false );
		++var;
	}
}

void Load_ItemKeyHandlerNext( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varItemKeyHandlerNext, sizeof( ItemKeyHandlerNext ) );
	varItemKeyHandler = varItemKeyHandlerNext;
	Load_ItemKeyHandler( false );
}

columnInfo_s * AllocLoad_columnInfo_t()
{
	return reinterpret_cast< columnInfo_s * >( DB_AllocStreamPos( 3 ) );
}

rectDef_s * AllocLoad_rectDef_t()
{
	return reinterpret_cast< rectDef_s * >( DB_AllocStreamPos( 3 ) );
}

listBoxDef_s * AllocLoad_listBoxDef_t()
{
	return reinterpret_cast< listBoxDef_s * >( DB_AllocStreamPos( 3 ) );
}

listBoxDef_s * * AllocLoad_listBoxDef_ptr()
{
	return reinterpret_cast< listBoxDef_s * * >( DB_AllocStreamPos( 3 ) );
}

editFieldDef_s * AllocLoad_editFieldDef_t()
{
	return reinterpret_cast< editFieldDef_s * >( DB_AllocStreamPos( 3 ) );
}

editFieldDef_s * * AllocLoad_editFieldDef_ptr()
{
	return reinterpret_cast< editFieldDef_s * * >( DB_AllocStreamPos( 3 ) );
}

multiDef_s * AllocLoad_multiDef_t()
{
	return reinterpret_cast< multiDef_s * >( DB_AllocStreamPos( 3 ) );
}

multiDef_s * * AllocLoad_multiDef_ptr()
{
	return reinterpret_cast< multiDef_s * * >( DB_AllocStreamPos( 3 ) );
}

windowDef_t * AllocLoad_windowDef_t()
{
	return reinterpret_cast< windowDef_t * >( DB_AllocStreamPos( 3 ) );
}

ItemKeyHandlerNext * AllocLoad_ItemKeyHandlerNext()
{
	return reinterpret_cast< ItemKeyHandlerNext * >( DB_AllocStreamPos( 3 ) );
}

ItemKeyHandler * AllocLoad_ItemKeyHandler()
{
	return reinterpret_cast< ItemKeyHandler * >( DB_AllocStreamPos( 3 ) );
}

itemDef_t * AllocLoad_itemDef_t()
{
	return reinterpret_cast< itemDef_t * >( DB_AllocStreamPos( 3 ) );
}

itemDef_t * * AllocLoad_itemDef_ptr()
{
	return reinterpret_cast< itemDef_t * * >( DB_AllocStreamPos( 3 ) );
}

menuDef_t * AllocLoad_menuDef_t()
{
	return reinterpret_cast< menuDef_t * >( DB_AllocStreamPos( 3 ) );
}

menuDef_t * * AllocLoad_menuDef_ptr()
{
	return reinterpret_cast< menuDef_t * * >( DB_AllocStreamPos( 3 ) );
}

MenuList * AllocLoad_MenuList()
{
	return reinterpret_cast< MenuList * >( DB_AllocStreamPos( 3 ) );
}

MenuList * * AllocLoad_MenuListPtr()
{
	return reinterpret_cast< MenuList * * >( DB_AllocStreamPos( 3 ) );
}

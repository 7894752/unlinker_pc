/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_ComWorld( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_COMWORLD, varComWorld );
	Load_Stream( atStreamStart, varComWorld, sizeof( ComWorld ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varComWorld->name;
	Load_XString( false );
	varqboolean = &varComWorld->isInUse;
	Load_qboolean( false );
	varuint = &varComWorld->primaryLightCount;
	Load_uint( false );
	if ( varComWorld->primaryLights )
	{
		if ( DB_IsFollowingPtr( varComWorld->primaryLights ) )
		{
			varComWorld->primaryLights = AllocLoad_ComPrimaryLight();
			DB_RegisterPointerTarget( varComWorld->primaryLights, "ComPrimaryLight" );
			varComPrimaryLight = varComWorld->primaryLights;
			Load_ComPrimaryLightArray( true, varComWorld->primaryLightCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varComWorld->primaryLights, "ComPrimaryLight", varComWorld->primaryLightCount );
		}
	}
	else if ( varComWorld->primaryLightCount )
	{
		DB_Fail( "ComWorld->primaryLights is missing" );
	}
	varComWaterHeader = &varComWorld->waterHeader;
	Load_ComWaterHeader( false );
	varuint = &varComWorld->numWaterCells;
	Load_uint( false );
	if ( varComWorld->waterCells )
	{
		if ( DB_IsFollowingPtr( varComWorld->waterCells ) )
		{
			varComWorld->waterCells = AllocLoad_ComWaterCell();
			DB_RegisterPointerTarget( varComWorld->waterCells, "ComWaterCell" );
			varComWaterCell = varComWorld->waterCells;
			Load_ComWaterCellArray( true, varComWorld->numWaterCells );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varComWorld->waterCells, "ComWaterCell", varComWorld->numWaterCells );
		}
	}
	else if ( varComWorld->numWaterCells )
	{
		DB_Fail( "ComWorld->waterCells is missing" );
	}
	varComBurnableHeader = &varComWorld->burnableHeader;
	Load_ComBurnableHeader( false );
	varuint = &varComWorld->numBurnableCells;
	Load_uint( false );
	if ( varComWorld->burnableCells )
	{
		if ( DB_IsFollowingPtr( varComWorld->burnableCells ) )
		{
			varComWorld->burnableCells = AllocLoad_ComBurnableCell();
			DB_RegisterPointerTarget( varComWorld->burnableCells, "ComBurnableCell" );
			varComBurnableCell = varComWorld->burnableCells;
			Load_ComBurnableCellArray( true, varComWorld->numBurnableCells );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varComWorld->burnableCells, "ComBurnableCell", varComWorld->numBurnableCells );
		}
	}
	else if ( varComWorld->numBurnableCells )
	{
		DB_Fail( "ComWorld->burnableCells is missing" );
	}
	DB_PopStreamPos();
}

void Load_ComWorldPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varComWorldPtr, sizeof( ComWorld * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varComWorldPtr )
	{
		if ( DB_IsFollowingPtr( *varComWorldPtr ) || DB_IsInsertedPtr( *varComWorldPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varComWorldPtr );
			*varComWorldPtr = AllocLoad_ComWorld();
			varComWorld = *varComWorldPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varComWorldPtr ) );
				DB_RegisterAliasSlot( insertSlot, "ComWorld" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varComWorldPtr ) ), "ComWorld" );
			}
			Load_ComWorld( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varComWorldPtr, "ComWorld" );
		}
	}
	DB_PopStreamPos();
}

void Load_ComWaterCell( bool atStreamStart )
{
	Load_Stream( atStreamStart, varComWaterCell, sizeof( ComWaterCell ) );
	varint16_t = &varComWaterCell->waterheight;
	Load_int16_t( false );
}

void Load_ComPrimaryLight( bool atStreamStart )
{
	Load_Stream( atStreamStart, varComPrimaryLight, sizeof( ComPrimaryLight ) );
	varint16_t = &varComPrimaryLight->primaryLightIndex;
	Load_int16_t( false );
	varvec3_t = &varComPrimaryLight->color;
	Load_vec3_t( false );
	varvec3_t = &varComPrimaryLight->dir;
	Load_vec3_t( false );
	varvec3_t = &varComPrimaryLight->origin;
	Load_vec3_t( false );
	varfloat = &varComPrimaryLight->radius;
	Load_float( false );
	varfloat = &varComPrimaryLight->cosHalfFovOuter;
	Load_float( false );
	varfloat = &varComPrimaryLight->cosHalfFovInner;
	Load_float( false );
	varfloat = &varComPrimaryLight->cosHalfFovExpanded;
	Load_float( false );
	varfloat = &varComPrimaryLight->rotationLimit;
	Load_float( false );
	varfloat = &varComPrimaryLight->translationLimit;
	Load_float( false );
	varXString = &varComPrimaryLight->defName;
	Load_XString( false );
}

void Load_ComPrimaryLightArray( bool atStreamStart, int count )
{
	ComPrimaryLight *var;
	int i;
	Load_StreamArray( atStreamStart, varComPrimaryLight, count, sizeof( ComPrimaryLight ) );
	var = varComPrimaryLight;
	for ( i = 0; i < count; ++i )
	{
		varComPrimaryLight = var;
		Load_ComPrimaryLight( false );
		++var;
	}
}

void Load_ComWaterCellArray( bool atStreamStart, int count )
{
	ComWaterCell *var;
	int i;
	Load_StreamArray( atStreamStart, varComWaterCell, count, sizeof( ComWaterCell ) );
	var = varComWaterCell;
	for ( i = 0; i < count; ++i )
	{
		varComWaterCell = var;
		Load_ComWaterCell( false );
		++var;
	}
}

byte * AllocLoad_ComBurnableSample()
{
	return reinterpret_cast< byte * >( DB_AllocStreamPos( 0 ) );
}

void Load_ComBurnableSampleArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varComBurnableSample, count, sizeof( byte ) );
}

void Load_ComBurnableCell( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varComBurnableCell, sizeof( ComBurnableCell ) );
	varint = &varComBurnableCell->x;
	Load_int( false );
	varint = &varComBurnableCell->y;
	Load_int( false );
	if ( varComBurnableCell->data )
	{
		if ( DB_IsFollowingPtr( varComBurnableCell->data ) )
		{
			varComBurnableCell->data = AllocLoad_ComBurnableSample();
			DB_RegisterPointerTarget( varComBurnableCell->data, "ComBurnableSample" );
			varComBurnableSample = varComBurnableCell->data;
			Load_ComBurnableSampleArray( true, 32 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varComBurnableCell->data, "ComBurnableSample", 32 );
		}
	}
}

void Load_ComBurnableCellArray( bool atStreamStart, int count )
{
	ComBurnableCell *var;
	int i;
	Load_StreamArray( atStreamStart, varComBurnableCell, count, sizeof( ComBurnableCell ) );
	var = varComBurnableCell;
	for ( i = 0; i < count; ++i )
	{
		varComBurnableCell = var;
		Load_ComBurnableCell( false );
		++var;
	}
}

void Load_ComWaterHeader( bool atStreamStart )
{
	Load_Stream( atStreamStart, varComWaterHeader, sizeof( ComWaterHeader ) );
	varint = &varComWaterHeader->minx;
	Load_int( false );
	varint = &varComWaterHeader->miny;
	Load_int( false );
	varint = &varComWaterHeader->maxx;
	Load_int( false );
	varint = &varComWaterHeader->maxy;
	Load_int( false );
}

void Load_ComBurnableHeader( bool atStreamStart )
{
	Load_Stream( atStreamStart, varComBurnableHeader, sizeof( ComBurnableHeader ) );
	varint = &varComBurnableHeader->minx;
	Load_int( false );
	varint = &varComBurnableHeader->miny;
	Load_int( false );
	varint = &varComBurnableHeader->maxx;
	Load_int( false );
	varint = &varComBurnableHeader->maxy;
	Load_int( false );
}

ComPrimaryLight * AllocLoad_ComPrimaryLight()
{
	return reinterpret_cast< ComPrimaryLight * >( DB_AllocStreamPos( 3 ) );
}

ComWaterCell * AllocLoad_ComWaterCell()
{
	return reinterpret_cast< ComWaterCell * >( DB_AllocStreamPos( 3 ) );
}

ComBurnableCell * AllocLoad_ComBurnableCell()
{
	return reinterpret_cast< ComBurnableCell * >( DB_AllocStreamPos( 3 ) );
}

ComWaterHeader * AllocLoad_ComWaterHeader()
{
	return reinterpret_cast< ComWaterHeader * >( DB_AllocStreamPos( 3 ) );
}

ComBurnableHeader * AllocLoad_ComBurnableHeader()
{
	return reinterpret_cast< ComBurnableHeader * >( DB_AllocStreamPos( 3 ) );
}

ComWorld * AllocLoad_ComWorld()
{
	return reinterpret_cast< ComWorld * >( DB_AllocStreamPos( 3 ) );
}

ComWorld * * AllocLoad_ComWorldPtr()
{
	return reinterpret_cast< ComWorld * * >( DB_AllocStreamPos( 3 ) );
}

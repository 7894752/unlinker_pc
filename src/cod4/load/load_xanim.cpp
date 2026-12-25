/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_XAnimIndices( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	if ( varXAnimParts->numframes < 256 )
	{
		if ( varXAnimIndices->_1 )
		{
			if ( DB_IsFollowingPtr( varXAnimIndices->_1 ) )
			{
				varXAnimIndices->_1 = AllocLoad_byte();
				DB_RegisterPointerTarget( varXAnimIndices->_1, "u8" );
				varbyte = varXAnimIndices->_1;
				Load_byteArray( true, varXAnimParts->indexCount );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varXAnimIndices->_1, "u8", varXAnimParts->indexCount );
			}
		}
		else if ( varXAnimParts->indexCount )
		{
			DB_Fail( "XAnimIndices->_1 is missing" );
		}
	}
	else
	{
		if ( varXAnimIndices->_2 )
		{
			if ( DB_IsFollowingPtr( varXAnimIndices->_2 ) )
			{
				varXAnimIndices->_2 = AllocLoad_ushort();
				DB_RegisterPointerTarget( varXAnimIndices->_2, "u16" );
				varushort = varXAnimIndices->_2;
				Load_ushortArray( true, varXAnimParts->indexCount );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varXAnimIndices->_2, "u16", varXAnimParts->indexCount );
			}
		}
		else if ( varXAnimParts->indexCount )
		{
			DB_Fail( "XAnimIndices->_2 is missing" );
		}
	}
}

void Load_XAnimDynamicIndicesDeltaQuat( bool atStreamStart )
{
	if ( varXAnimParts->numframes < 256 )
	{
		if ( !atStreamStart )
			DB_Fail( "expected atStreamStart in Load_XAnimDynamicIndicesDeltaQuat" );
		Load_Stream( true, varXAnimDynamicIndicesDeltaQuat, 0 );
		varbyte = varXAnimDynamicIndicesDeltaQuat->_1;
		Load_byteArray( true, varXAnimDeltaPartQuat->size + 1 );
	}
	else
	{
		if ( !atStreamStart )
			DB_Fail( "expected atStreamStart in Load_XAnimDynamicIndicesDeltaQuat" );
		Load_Stream( true, varXAnimDynamicIndicesDeltaQuat, 0 );
		varUnsignedShort = varXAnimDynamicIndicesDeltaQuat->_2;
		Load_UnsignedShortArray( true, varXAnimDeltaPartQuat->size + 1 );
	}
}

void Load_XAnimDeltaPartQuatDataFrames( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	if ( !atStreamStart )
		DB_Fail( "expected atStreamStart in Load_XAnimDeltaPartQuatDataFrames" );
	Load_Stream( true, varXAnimDeltaPartQuatDataFrames, 4 );
	varXAnimDynamicIndicesDeltaQuat = &varXAnimDeltaPartQuatDataFrames->indices;
	Load_XAnimDynamicIndicesDeltaQuat( true );
	if ( varXAnimDeltaPartQuatDataFrames->frames )
	{
		if ( DB_IsFollowingPtr( varXAnimDeltaPartQuatDataFrames->frames ) )
		{
			varXAnimDeltaPartQuatDataFrames->frames = reinterpret_cast< XQuat2 * >( DB_AllocStreamPos( 3 ) );
			DB_RegisterPointerTarget( varXAnimDeltaPartQuatDataFrames->frames, "XQuat2" );
			varXQuat2 = varXAnimDeltaPartQuatDataFrames->frames;
			Load_XQuat2Array( true, varXAnimDeltaPartQuat->size ? varXAnimDeltaPartQuat->size + 1 : 0 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimDeltaPartQuatDataFrames->frames, "XQuat2", varXAnimDeltaPartQuat->size ? varXAnimDeltaPartQuat->size + 1 : 0 );
		}
	}
	else if ( varXAnimDeltaPartQuat->size ? varXAnimDeltaPartQuat->size + 1 : 0 )
	{
		DB_Fail( "XAnimDeltaPartQuatDataFrames->frames is missing" );
	}
}

void Load_XAnimDeltaPartQuatData( bool atStreamStart )
{
	if ( varXAnimDeltaPartQuat->size )
	{
		varXAnimDeltaPartQuatDataFrames = &varXAnimDeltaPartQuatData->frames;
		Load_XAnimDeltaPartQuatDataFrames( atStreamStart );
	}
	else
	{
		varXQuat2 = &varXAnimDeltaPartQuatData->frame0;
		Load_XQuat2( atStreamStart );
	}
}

void Load_XAnimDeltaPart( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXAnimDeltaPart, sizeof( XAnimDeltaPart ) );
	if ( varXAnimDeltaPart->trans )
	{
		if ( DB_IsFollowingPtr( varXAnimDeltaPart->trans ) )
		{
			varXAnimDeltaPart->trans = AllocLoad_XAnimPartTrans();
			DB_RegisterPointerTarget( varXAnimDeltaPart->trans, "XAnimPartTrans" );
			varXAnimPartTrans = varXAnimDeltaPart->trans;
			Load_XAnimPartTrans( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimDeltaPart->trans, "XAnimPartTrans" );
		}
	}
	if ( varXAnimDeltaPart->quat )
	{
		if ( DB_IsFollowingPtr( varXAnimDeltaPart->quat ) )
		{
			varXAnimDeltaPart->quat = AllocLoad_XAnimDeltaPartQuat();
			DB_RegisterPointerTarget( varXAnimDeltaPart->quat, "XAnimDeltaPartQuat" );
			varXAnimDeltaPartQuat = varXAnimDeltaPart->quat;
			Load_XAnimDeltaPartQuat( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimDeltaPart->quat, "XAnimDeltaPartQuat" );
		}
	}
}

void Load_XAnimParts( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_XANIMPARTS, varXAnimParts );
	Load_Stream( atStreamStart, varXAnimParts, sizeof( XAnimParts ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varXAnimParts->name;
	Load_XString( false );
	varushort = &varXAnimParts->dataByteCount;
	Load_ushort( false );
	varushort = &varXAnimParts->dataShortCount;
	Load_ushort( false );
	varushort = &varXAnimParts->dataIntCount;
	Load_ushort( false );
	varushort = &varXAnimParts->randomDataByteCount;
	Load_ushort( false );
	varushort = &varXAnimParts->randomDataIntCount;
	Load_ushort( false );
	varUnsignedShort = &varXAnimParts->numframes;
	Load_UnsignedShort( false );
	varuint = &varXAnimParts->randomDataShortCount;
	Load_uint( false );
	varuint = &varXAnimParts->indexCount;
	Load_uint( false );
	varfloat = &varXAnimParts->framerate;
	Load_float( false );
	varfloat = &varXAnimParts->frequency;
	Load_float( false );
	if ( varXAnimParts->names )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->names ) )
		{
			varXAnimParts->names = AllocLoad_ScriptString();
			DB_RegisterPointerTarget( varXAnimParts->names, "u16" );
			varScriptString = varXAnimParts->names;
			Load_ScriptStringArray( true, varXAnimParts->boneCount[9] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->names, "u16", varXAnimParts->boneCount[9] );
		}
	}
	else if ( varXAnimParts->boneCount[9] )
	{
		DB_Fail( "XAnimParts->names is missing" );
	}
	if ( varXAnimParts->notify )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->notify ) )
		{
			varXAnimParts->notify = AllocLoad_XAnimNotifyInfo();
			DB_RegisterPointerTarget( varXAnimParts->notify, "XAnimNotifyInfo" );
			varXAnimNotifyInfo = varXAnimParts->notify;
			Load_XAnimNotifyInfoArray( true, varXAnimParts->notifyCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->notify, "XAnimNotifyInfo", varXAnimParts->notifyCount );
		}
	}
	else if ( varXAnimParts->notifyCount )
	{
		DB_Fail( "XAnimParts->notify is missing" );
	}
	if ( varXAnimParts->deltaPart )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->deltaPart ) )
		{
			varXAnimParts->deltaPart = AllocLoad_XAnimDeltaPart();
			DB_RegisterPointerTarget( varXAnimParts->deltaPart, "XAnimDeltaPart" );
			varXAnimDeltaPart = varXAnimParts->deltaPart;
			Load_XAnimDeltaPart( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->deltaPart, "XAnimDeltaPart" );
		}
	}
	if ( varXAnimParts->dataByte )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->dataByte ) )
		{
			varXAnimParts->dataByte = AllocLoad_byte();
			DB_RegisterPointerTarget( varXAnimParts->dataByte, "u8" );
			varbyte = varXAnimParts->dataByte;
			Load_byteArray( true, varXAnimParts->dataByteCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->dataByte, "u8", varXAnimParts->dataByteCount );
		}
	}
	else if ( varXAnimParts->dataByteCount )
	{
		DB_Fail( "XAnimParts->dataByte is missing" );
	}
	if ( varXAnimParts->dataShort )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->dataShort ) )
		{
			varXAnimParts->dataShort = AllocLoad_short();
			DB_RegisterPointerTarget( varXAnimParts->dataShort, "u16" );
			varshort = varXAnimParts->dataShort;
			Load_shortArray( true, varXAnimParts->dataShortCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->dataShort, "u16", varXAnimParts->dataShortCount );
		}
	}
	else if ( varXAnimParts->dataShortCount )
	{
		DB_Fail( "XAnimParts->dataShort is missing" );
	}
	if ( varXAnimParts->dataInt )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->dataInt ) )
		{
			varXAnimParts->dataInt = AllocLoad_int();
			DB_RegisterPointerTarget( varXAnimParts->dataInt, "u32" );
			varint = varXAnimParts->dataInt;
			Load_intArray( true, varXAnimParts->dataIntCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->dataInt, "u32", varXAnimParts->dataIntCount );
		}
	}
	else if ( varXAnimParts->dataIntCount )
	{
		DB_Fail( "XAnimParts->dataInt is missing" );
	}
	if ( varXAnimParts->randomDataShort )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->randomDataShort ) )
		{
			varXAnimParts->randomDataShort = AllocLoad_short();
			DB_RegisterPointerTarget( varXAnimParts->randomDataShort, "u16" );
			varshort = varXAnimParts->randomDataShort;
			Load_shortArray( true, varXAnimParts->randomDataShortCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->randomDataShort, "u16", varXAnimParts->randomDataShortCount );
		}
	}
	else if ( varXAnimParts->randomDataShortCount )
	{
		DB_Fail( "XAnimParts->randomDataShort is missing" );
	}
	if ( varXAnimParts->randomDataByte )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->randomDataByte ) )
		{
			varXAnimParts->randomDataByte = AllocLoad_byte();
			DB_RegisterPointerTarget( varXAnimParts->randomDataByte, "u8" );
			varbyte = varXAnimParts->randomDataByte;
			Load_byteArray( true, varXAnimParts->randomDataByteCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->randomDataByte, "u8", varXAnimParts->randomDataByteCount );
		}
	}
	else if ( varXAnimParts->randomDataByteCount )
	{
		DB_Fail( "XAnimParts->randomDataByte is missing" );
	}
	if ( varXAnimParts->randomDataInt )
	{
		if ( DB_IsFollowingPtr( varXAnimParts->randomDataInt ) )
		{
			varXAnimParts->randomDataInt = AllocLoad_int();
			DB_RegisterPointerTarget( varXAnimParts->randomDataInt, "u32" );
			varint = varXAnimParts->randomDataInt;
			Load_intArray( true, varXAnimParts->randomDataIntCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAnimParts->randomDataInt, "u32", varXAnimParts->randomDataIntCount );
		}
	}
	else if ( varXAnimParts->randomDataIntCount )
	{
		DB_Fail( "XAnimParts->randomDataInt is missing" );
	}
	varXAnimIndices = &varXAnimParts->indices;
	Load_XAnimIndices( false );
	DB_PopStreamPos();
}

void Load_XAnimPartsPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXAnimPartsPtr, sizeof( XAnimParts * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varXAnimPartsPtr )
	{
		if ( DB_IsFollowingPtr( *varXAnimPartsPtr ) || DB_IsInsertedPtr( *varXAnimPartsPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varXAnimPartsPtr );
			*varXAnimPartsPtr = AllocLoad_XAnimParts();
			varXAnimParts = *varXAnimPartsPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varXAnimPartsPtr ) );
				DB_RegisterAliasSlot( insertSlot, "XAnimParts" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varXAnimPartsPtr ) ), "XAnimParts" );
			}
			Load_XAnimParts( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varXAnimPartsPtr, "XAnimParts" );
		}
	}
	DB_PopStreamPos();
}

void Load_XAnimDeltaPartQuat( bool atStreamStart )
{
	if ( !atStreamStart )
		DB_Fail( "expected atStreamStart in Load_XAnimDeltaPartQuat" );
	Load_Stream( true, varXAnimDeltaPartQuat, 4 );
	varXAnimDeltaPartQuatData = &varXAnimDeltaPartQuat->u;
	Load_XAnimDeltaPartQuatData( true );
	varUnsignedShort = &varXAnimDeltaPartQuat->size;
	Load_UnsignedShort( false );
}

void Load_XAnimDynamicIndicesTrans( bool atStreamStart )
{
	if ( varXAnimParts->numframes < 256 )
	{
		if ( !atStreamStart )
			DB_Fail( "expected atStreamStart in Load_XAnimDynamicIndicesTrans" );
		Load_Stream( true, varXAnimDynamicIndicesTrans, 0 );
		varbyte = varXAnimDynamicIndicesTrans->_1;
		Load_byteArray( true, varXAnimPartTrans->size + 1 );
	}
	else
	{
		if ( !atStreamStart )
			DB_Fail( "expected atStreamStart in Load_XAnimDynamicIndicesTrans" );
		Load_Stream( true, varXAnimDynamicIndicesTrans, 0 );
		varUnsignedShort = varXAnimDynamicIndicesTrans->_2;
		Load_UnsignedShortArray( true, varXAnimPartTrans->size + 1 );
	}
}

void Load_UShortVec( bool atStreamStart )
{
	Load_Stream( atStreamStart, varUShortVec, sizeof( UShortVec ) );
	varUnsignedShort = *varUShortVec;
	Load_UnsignedShortArray( false, 3 );
}

void Load_UShortVecArray( bool atStreamStart, int count )
{
	UShortVec *var;
	int i;
	Load_StreamArray( atStreamStart, varUShortVec, count, sizeof( UShortVec ) );
	var = varUShortVec;
	for ( i = 0; i < count; ++i )
	{
		varUShortVec = var;
		Load_UShortVec( false );
		++var;
	}
}

UShortVec * AllocLoad_UShortVec()
{
	return reinterpret_cast< UShortVec * >( DB_AllocStreamPos( 3 ) );
}

void Load_XAnimDynamicFrames( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	if ( varXAnimPartTrans->smallTrans )
	{
		if ( varXAnimDynamicFrames->_1 )
		{
			if ( DB_IsFollowingPtr( varXAnimDynamicFrames->_1 ) )
			{
				varXAnimDynamicFrames->_1 = AllocLoad_ByteVec();
				DB_RegisterPointerTarget( varXAnimDynamicFrames->_1, "ByteVec" );
				varByteVec = varXAnimDynamicFrames->_1;
				Load_ByteVecArray( true, varXAnimPartTrans->size ? varXAnimPartTrans->size + 1 : 0 );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varXAnimDynamicFrames->_1, "ByteVec", varXAnimPartTrans->size ? varXAnimPartTrans->size + 1 : 0 );
			}
		}
		else if ( varXAnimPartTrans->size ? varXAnimPartTrans->size + 1 : 0 )
		{
			DB_Fail( "XAnimDynamicFrames->_1 is missing" );
		}
	}
	else
	{
		if ( varXAnimDynamicFrames->_2 )
		{
			if ( DB_IsFollowingPtr( varXAnimDynamicFrames->_2 ) )
			{
				varXAnimDynamicFrames->_2 = AllocLoad_UShortVec();
				DB_RegisterPointerTarget( varXAnimDynamicFrames->_2, "UShortVec" );
				varUShortVec = varXAnimDynamicFrames->_2;
				Load_UShortVecArray( true, varXAnimPartTrans->size ? varXAnimPartTrans->size + 1 : 0 );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varXAnimDynamicFrames->_2, "UShortVec", varXAnimPartTrans->size ? varXAnimPartTrans->size + 1 : 0 );
			}
		}
		else if ( varXAnimPartTrans->size ? varXAnimPartTrans->size + 1 : 0 )
		{
			DB_Fail( "XAnimDynamicFrames->_2 is missing" );
		}
	}
}

void Load_XAnimPartTransFrames( bool atStreamStart )
{
	if ( !atStreamStart )
		DB_Fail( "expected atStreamStart in Load_XAnimPartTransFrames" );
	Load_Stream( true, varXAnimPartTransFrames, 28 );
	varXAnimDynamicIndicesTrans = &varXAnimPartTransFrames->indices;
	Load_XAnimDynamicIndicesTrans( true );
	varvec3_t = &varXAnimPartTransFrames->mins;
	Load_vec3_t( false );
	varvec3_t = &varXAnimPartTransFrames->size;
	Load_vec3_t( false );
	varXAnimDynamicFrames = &varXAnimPartTransFrames->frames;
	Load_XAnimDynamicFrames( false );
}

void Load_XAnimPartTransData( bool atStreamStart )
{
	if ( varXAnimPartTrans->size )
	{
		varXAnimPartTransFrames = &varXAnimPartTransData->frames;
		Load_XAnimPartTransFrames( atStreamStart );
	}
	else
	{
		varvec3_t = &varXAnimPartTransData->frame0;
		Load_vec3_t( atStreamStart );
	}
}

void Load_XAnimPartTrans( bool atStreamStart )
{
	if ( !atStreamStart )
		DB_Fail( "expected atStreamStart in Load_XAnimPartTrans" );
	Load_Stream( true, varXAnimPartTrans, 4 );
	varXAnimPartTransData = &varXAnimPartTrans->u;
	Load_XAnimPartTransData( true );
	varUnsignedShort = &varXAnimPartTrans->size;
	Load_UnsignedShort( false );
}

void Load_XAnimNotifyInfo( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXAnimNotifyInfo, sizeof( XAnimNotifyInfo ) );
	varScriptString = &varXAnimNotifyInfo->name;
	Load_ScriptString( false );
	varfloat = &varXAnimNotifyInfo->time;
	Load_float( false );
}

void Load_XAnimNotifyInfoArray( bool atStreamStart, int count )
{
	XAnimNotifyInfo *var;
	int i;
	Load_StreamArray( atStreamStart, varXAnimNotifyInfo, count, sizeof( XAnimNotifyInfo ) );
	var = varXAnimNotifyInfo;
	for ( i = 0; i < count; ++i )
	{
		varXAnimNotifyInfo = var;
		Load_XAnimNotifyInfo( false );
		++var;
	}
}

XAnimDeltaPartQuat * AllocLoad_XAnimDeltaPartQuat()
{
	return reinterpret_cast< XAnimDeltaPartQuat * >( DB_AllocStreamPos( 3 ) );
}

XAnimPartTrans * AllocLoad_XAnimPartTrans()
{
	return reinterpret_cast< XAnimPartTrans * >( DB_AllocStreamPos( 3 ) );
}

XAnimDeltaPart * AllocLoad_XAnimDeltaPart()
{
	return reinterpret_cast< XAnimDeltaPart * >( DB_AllocStreamPos( 3 ) );
}

XAnimNotifyInfo * AllocLoad_XAnimNotifyInfo()
{
	return reinterpret_cast< XAnimNotifyInfo * >( DB_AllocStreamPos( 3 ) );
}

XAnimParts * AllocLoad_XAnimParts()
{
	return reinterpret_cast< XAnimParts * >( DB_AllocStreamPos( 3 ) );
}

XAnimParts * * AllocLoad_XAnimPartsPtr()
{
	return reinterpret_cast< XAnimParts * * >( DB_AllocStreamPos( 3 ) );
}

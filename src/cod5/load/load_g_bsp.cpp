/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_PathData( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPathData, sizeof( PathData ) );
	varuint = &varPathData->nodeCount;
	Load_uint( false );
	if ( varPathData->nodes )
	{
		if ( DB_IsFollowingPtr( varPathData->nodes ) )
		{
			varPathData->nodes = AllocLoad_pathnode_t();
			DB_RegisterPointerTarget( varPathData->nodes, "pathnode_t" );
			varpathnode_t = varPathData->nodes;
			Load_pathnode_tArray( true, varPathData->nodeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPathData->nodes, "pathnode_t", varPathData->nodeCount );
		}
	}
	else if ( varPathData->nodeCount )
	{
		DB_Fail( "PathData->nodes is missing" );
	}
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varPathData->basenodes )
	{
		if ( DB_IsFollowingPtr( varPathData->basenodes ) )
		{
			varPathData->basenodes = AllocLoad_pathbasenode_t();
			DB_RegisterPointerTarget( varPathData->basenodes, "pathbasenode_t" );
			varpathbasenode_t = varPathData->basenodes;
			Load_pathbasenode_tArray( true, varPathData->nodeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPathData->basenodes, "pathbasenode_t", varPathData->nodeCount );
		}
	}
	else if ( varPathData->nodeCount )
	{
		DB_Fail( "PathData->basenodes is missing" );
	}
	DB_PopStreamPos();
	varuint = &varPathData->chainNodeCount;
	Load_uint( false );
	if ( varPathData->chainNodeForNode )
	{
		if ( DB_IsFollowingPtr( varPathData->chainNodeForNode ) )
		{
			varPathData->chainNodeForNode = AllocLoad_UnsignedShort();
			DB_RegisterPointerTarget( varPathData->chainNodeForNode, "u16" );
			varUnsignedShort = varPathData->chainNodeForNode;
			Load_UnsignedShortArray( true, varPathData->nodeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPathData->chainNodeForNode, "u16", varPathData->nodeCount );
		}
	}
	else if ( varPathData->nodeCount )
	{
		DB_Fail( "PathData->chainNodeForNode is missing" );
	}
	if ( varPathData->nodeForChainNode )
	{
		if ( DB_IsFollowingPtr( varPathData->nodeForChainNode ) )
		{
			varPathData->nodeForChainNode = AllocLoad_UnsignedShort();
			DB_RegisterPointerTarget( varPathData->nodeForChainNode, "u16" );
			varUnsignedShort = varPathData->nodeForChainNode;
			Load_UnsignedShortArray( true, varPathData->nodeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPathData->nodeForChainNode, "u16", varPathData->nodeCount );
		}
	}
	else if ( varPathData->nodeCount )
	{
		DB_Fail( "PathData->nodeForChainNode is missing" );
	}
	varint = &varPathData->visBytes;
	Load_int( false );
	if ( varPathData->pathVis )
	{
		if ( DB_IsFollowingPtr( varPathData->pathVis ) )
		{
			varPathData->pathVis = AllocLoad_byte();
			DB_RegisterPointerTarget( varPathData->pathVis, "u8" );
			varbyte = varPathData->pathVis;
			Load_byteArray( true, varPathData->visBytes );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPathData->pathVis, "u8", varPathData->visBytes );
		}
	}
	else if ( varPathData->visBytes )
	{
		DB_Fail( "PathData->pathVis is missing" );
	}
	varint = &varPathData->nodeTreeCount;
	Load_int( false );
	if ( varPathData->nodeTree )
	{
		if ( DB_IsFollowingPtr( varPathData->nodeTree ) )
		{
			varPathData->nodeTree = AllocLoad_pathnode_tree_t();
			DB_RegisterPointerTarget( varPathData->nodeTree, "pathnode_tree_t" );
			varpathnode_tree_t = varPathData->nodeTree;
			Load_pathnode_tree_tArray( true, varPathData->nodeTreeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPathData->nodeTree, "pathnode_tree_t", varPathData->nodeTreeCount );
		}
	}
	else if ( varPathData->nodeTreeCount )
	{
		DB_Fail( "PathData->nodeTree is missing" );
	}
}

void Load_GameWorldSp( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_GAMEWORLD_SP, varGameWorldSp );
	Load_Stream( atStreamStart, varGameWorldSp, sizeof( GameWorldSp ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varGameWorldSp->name;
	Load_XString( false );
	varPathData = &varGameWorldSp->path;
	Load_PathData( false );
	DB_PopStreamPos();
}

void Load_GameWorldMp( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_GAMEWORLD_MP, varGameWorldMp );
	Load_Stream( atStreamStart, varGameWorldMp, sizeof( GameWorldMp ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varGameWorldMp->name;
	Load_XString( false );
	varPathData = &varGameWorldMp->path;
	Load_PathData( false );
	DB_PopStreamPos();
}

void Load_GameWorldSpPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGameWorldSpPtr, sizeof( GameWorldSp * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varGameWorldSpPtr )
	{
		if ( DB_IsFollowingPtr( *varGameWorldSpPtr ) || DB_IsInsertedPtr( *varGameWorldSpPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varGameWorldSpPtr );
			*varGameWorldSpPtr = AllocLoad_GameWorldSp();
			varGameWorldSp = *varGameWorldSpPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varGameWorldSpPtr ) );
				DB_RegisterAliasSlot( insertSlot, "GameWorldSp" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varGameWorldSpPtr ) ), "GameWorldSp" );
			}
			Load_GameWorldSp( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varGameWorldSpPtr, "GameWorldSp" );
		}
	}
	DB_PopStreamPos();
}

void Load_GameWorldMpPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGameWorldMpPtr, sizeof( GameWorldMp * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varGameWorldMpPtr )
	{
		if ( DB_IsFollowingPtr( *varGameWorldMpPtr ) || DB_IsInsertedPtr( *varGameWorldMpPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varGameWorldMpPtr );
			*varGameWorldMpPtr = AllocLoad_GameWorldMp();
			varGameWorldMp = *varGameWorldMpPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varGameWorldMpPtr ) );
				DB_RegisterAliasSlot( insertSlot, "GameWorldMp" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varGameWorldMpPtr ) ), "GameWorldMp" );
			}
			Load_GameWorldMp( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varGameWorldMpPtr, "GameWorldMp" );
		}
	}
	DB_PopStreamPos();
}

PathData * AllocLoad_PathData()
{
	return reinterpret_cast< PathData * >( DB_AllocStreamPos( 3 ) );
}

GameWorldSp * AllocLoad_GameWorldSp()
{
	return reinterpret_cast< GameWorldSp * >( DB_AllocStreamPos( 3 ) );
}

GameWorldSp * * AllocLoad_GameWorldSpPtr()
{
	return reinterpret_cast< GameWorldSp * * >( DB_AllocStreamPos( 3 ) );
}

GameWorldMp * AllocLoad_GameWorldMp()
{
	return reinterpret_cast< GameWorldMp * >( DB_AllocStreamPos( 3 ) );
}

GameWorldMp * * AllocLoad_GameWorldMpPtr()
{
	return reinterpret_cast< GameWorldMp * * >( DB_AllocStreamPos( 3 ) );
}

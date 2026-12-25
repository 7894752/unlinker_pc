/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_pathlink_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varpathlink_t, sizeof( pathlink_s ) );
	varfloat = &varpathlink_t->fDist;
	Load_float( false );
	varUnsignedShort = &varpathlink_t->nodeNum;
	Load_UnsignedShort( false );
}

void Load_pathlink_tArray( bool atStreamStart, int count )
{
	pathlink_s *var;
	int i;
	Load_StreamArray( atStreamStart, varpathlink_t, count, sizeof( pathlink_s ) );
	var = varpathlink_t;
	for ( i = 0; i < count; ++i )
	{
		varpathlink_t = var;
		Load_pathlink_t( false );
		++var;
	}
}

void Load_nodeType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varnodeType, sizeof( nodeType ) );
}

pathlink_s * AllocLoad_pathlink_t()
{
	return reinterpret_cast< pathlink_s * >( DB_AllocStreamPos( 3 ) );
}

void Load_pathnode_constant_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varpathnode_constant_t, sizeof( pathnode_constant_t ) );
	varnodeType = &varpathnode_constant_t->type;
	Load_nodeType( false );
	varUnsignedShort = &varpathnode_constant_t->spawnflags;
	Load_UnsignedShort( false );
	varScriptString = &varpathnode_constant_t->targetname;
	Load_ScriptString( false );
	varScriptString = &varpathnode_constant_t->script_linkName;
	Load_ScriptString( false );
	varScriptString = &varpathnode_constant_t->script_noteworthy;
	Load_ScriptString( false );
	varScriptString = &varpathnode_constant_t->target;
	Load_ScriptString( false );
	varScriptString = &varpathnode_constant_t->animscript;
	Load_ScriptString( false );
	varvec3_t = &varpathnode_constant_t->vOrigin;
	Load_vec3_t( false );
	varfloat = &varpathnode_constant_t->fAngle;
	Load_float( false );
	varvec2_t = &varpathnode_constant_t->forward;
	Load_vec2_t( false );
	varfloat = &varpathnode_constant_t->fRadius;
	Load_float( false );
	varfloat = &varpathnode_constant_t->minUseDistSq;
	Load_float( false );
	varshort = varpathnode_constant_t->wOverlapNode;
	Load_shortArray( false, 2 );
	varshort = &varpathnode_constant_t->wChainId;
	Load_short( false );
	varshort = &varpathnode_constant_t->wChainDepth;
	Load_short( false );
	varshort = &varpathnode_constant_t->wChainParent;
	Load_short( false );
	varushort = &varpathnode_constant_t->totalLinkCount;
	Load_ushort( false );
	if ( varpathnode_constant_t->Links )
	{
		if ( DB_IsFollowingPtr( varpathnode_constant_t->Links ) )
		{
			varpathnode_constant_t->Links = AllocLoad_pathlink_t();
			DB_RegisterPointerTarget( varpathnode_constant_t->Links, "pathlink_t" );
			varpathlink_t = varpathnode_constant_t->Links;
			Load_pathlink_tArray( true, varpathnode_constant_t->totalLinkCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varpathnode_constant_t->Links, "pathlink_t", varpathnode_constant_t->totalLinkCount );
		}
	}
	else if ( varpathnode_constant_t->totalLinkCount )
	{
		DB_Fail( "pathnode_constant_t->Links is missing" );
	}
}

void Load_pathnode_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varpathnode_t, sizeof( pathnode_t ) );
	varpathnode_constant_t = &varpathnode_t->constant;
	Load_pathnode_constant_t( false );
}

void Load_pathnode_tArray( bool atStreamStart, int count )
{
	pathnode_t *var;
	int i;
	Load_StreamArray( atStreamStart, varpathnode_t, count, sizeof( pathnode_t ) );
	var = varpathnode_t;
	for ( i = 0; i < count; ++i )
	{
		varpathnode_t = var;
		Load_pathnode_t( false );
		++var;
	}
}

void Load_pathnode_tree_nodes_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varpathnode_tree_nodes_t, sizeof( pathnode_tree_nodes_t ) );
	varint = &varpathnode_tree_nodes_t->nodeCount;
	Load_int( false );
	if ( varpathnode_tree_nodes_t->nodes )
	{
		if ( DB_IsFollowingPtr( varpathnode_tree_nodes_t->nodes ) )
		{
			varpathnode_tree_nodes_t->nodes = AllocLoad_ushort();
			DB_RegisterPointerTarget( varpathnode_tree_nodes_t->nodes, "u16" );
			varushort = varpathnode_tree_nodes_t->nodes;
			Load_ushortArray( true, varpathnode_tree_nodes_t->nodeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varpathnode_tree_nodes_t->nodes, "u16", varpathnode_tree_nodes_t->nodeCount );
		}
	}
	else if ( varpathnode_tree_nodes_t->nodeCount )
	{
		DB_Fail( "pathnode_tree_nodes_t->nodes is missing" );
	}
}

void Load_pathnode_tree_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varpathnode_tree_ptr, sizeof( pathnode_tree_t * ) );
	if ( *varpathnode_tree_ptr )
	{
		if ( DB_IsFollowingPtr( *varpathnode_tree_ptr ) )
		{
			*varpathnode_tree_ptr = AllocLoad_pathnode_tree_t();
			DB_RegisterPointerTarget( *varpathnode_tree_ptr, "pathnode_tree_t" );
			varpathnode_tree_t = *varpathnode_tree_ptr;
			Load_pathnode_tree_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varpathnode_tree_ptr, "pathnode_tree_t" );
		}
	}
}

pathnode_tree_t * AllocLoad_pathnode_tree_t()
{
	return reinterpret_cast< pathnode_tree_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_pathnode_tree_ptrArray( bool atStreamStart, int count )
{
	pathnode_tree_t * *var;
	int i;
	Load_StreamArray( atStreamStart, varpathnode_tree_ptr, count, sizeof( pathnode_tree_t * ) );
	var = varpathnode_tree_ptr;
	for ( i = 0; i < count; ++i )
	{
		varpathnode_tree_ptr = var;
		Load_pathnode_tree_ptr( false );
		++var;
	}
}

void Load_pathnode_tree_info_t( bool atStreamStart )
{
	if ( varpathnode_tree_t->axis >= 0 )
	{
		varpathnode_tree_ptr = varpathnode_tree_info_t->child;
		Load_pathnode_tree_ptrArray( atStreamStart, 2 );
	}
	else
	{
		varpathnode_tree_nodes_t = &varpathnode_tree_info_t->s;
		Load_pathnode_tree_nodes_t( atStreamStart );
	}
}

void Load_pathnode_tree_t( bool atStreamStart )
{
	DB_RegisterPointerTarget( varpathnode_tree_t, "pathnode_tree_t" );
	Load_Stream( atStreamStart, varpathnode_tree_t, sizeof( pathnode_tree_t ) );
	varint = &varpathnode_tree_t->axis;
	Load_int( false );
	varfloat = &varpathnode_tree_t->dist;
	Load_float( false );
	varpathnode_tree_info_t = &varpathnode_tree_t->u;
	Load_pathnode_tree_info_t( false );
}

void Load_pathnode_tree_tArray( bool atStreamStart, int count )
{
	pathnode_tree_t *var;
	int i;
	Load_StreamArray( atStreamStart, varpathnode_tree_t, count, sizeof( pathnode_tree_t ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varpathnode_tree_t[i], "pathnode_tree_t" );
	}
	var = varpathnode_tree_t;
	for ( i = 0; i < count; ++i )
	{
		varpathnode_tree_t = var;
		Load_pathnode_tree_t( false );
		++var;
	}
}

nodeType * AllocLoad_nodeType()
{
	return reinterpret_cast< nodeType * >( DB_AllocStreamPos( 3 ) );
}

void Load_nodeTypeArray( bool atStreamStart, int count )
{
	nodeType *var;
	int i;
	Load_StreamArray( atStreamStart, varnodeType, count, sizeof( nodeType ) );
	var = varnodeType;
	for ( i = 0; i < count; ++i )
	{
		varnodeType = var;
		Load_nodeType( false );
		++var;
	}
}

pathnode_constant_t * AllocLoad_pathnode_constant_t()
{
	return reinterpret_cast< pathnode_constant_t * >( DB_AllocStreamPos( 3 ) );
}

pathnode_t * AllocLoad_pathnode_t()
{
	return reinterpret_cast< pathnode_t * >( DB_AllocStreamPos( 3 ) );
}

pathbasenode_t * AllocLoad_pathbasenode_t()
{
	return reinterpret_cast< pathbasenode_t * >( DB_AllocStreamPos( 15 ) );
}

void Load_pathbasenode_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varpathbasenode_t, sizeof( pathbasenode_t ) );
}

void Load_pathbasenode_tArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varpathbasenode_t, count, sizeof( pathbasenode_t ) );
}

pathnode_tree_nodes_t * AllocLoad_pathnode_tree_nodes_t()
{
	return reinterpret_cast< pathnode_tree_nodes_t * >( DB_AllocStreamPos( 3 ) );
}

pathnode_tree_t * * AllocLoad_pathnode_tree_ptr()
{
	return reinterpret_cast< pathnode_tree_t * * >( DB_AllocStreamPos( 3 ) );
}

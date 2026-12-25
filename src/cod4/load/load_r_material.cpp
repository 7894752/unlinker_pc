/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_MaterialStreamRouting( bool atStreamStart )
{
	DB_RegisterPointerTarget( varMaterialStreamRouting, "MaterialStreamRouting" );
	Load_Stream( atStreamStart, varMaterialStreamRouting, sizeof( MaterialStreamRouting ) );
}

void Load_MaterialStreamRoutingArray( bool atStreamStart, int count )
{
	MaterialStreamRouting *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialStreamRouting, count, sizeof( MaterialStreamRouting ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varMaterialStreamRouting[i], "MaterialStreamRouting" );
	}
	var = varMaterialStreamRouting;
	for ( i = 0; i < count; ++i )
	{
		varMaterialStreamRouting = var;
		Load_MaterialStreamRouting( false );
		++var;
	}
}

void Load_GfxVertexShaderLoadDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxVertexShaderLoadDef, sizeof( GfxVertexShaderLoadDef ) );
	varushort = &varGfxVertexShaderLoadDef->programSize;
	Load_ushort( false );
	varushort = &varGfxVertexShaderLoadDef->loadForRenderer;
	Load_ushort( false );
	if ( varGfxVertexShaderLoadDef->program )
	{
		if ( DB_IsFollowingPtr( varGfxVertexShaderLoadDef->program ) )
		{
			varGfxVertexShaderLoadDef->program = AllocLoad_DWORD();
			DB_RegisterPointerTarget( varGfxVertexShaderLoadDef->program, "u32" );
			varDWORD = varGfxVertexShaderLoadDef->program;
			Load_DWORDArray( true, varGfxVertexShaderLoadDef->programSize );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxVertexShaderLoadDef->program, "u32", varGfxVertexShaderLoadDef->programSize );
		}
	}
	else if ( varGfxVertexShaderLoadDef->programSize )
	{
		DB_Fail( "GfxVertexShaderLoadDef->program is missing" );
	}
}

void Load_GfxPixelShaderLoadDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxPixelShaderLoadDef, sizeof( GfxPixelShaderLoadDef ) );
	varushort = &varGfxPixelShaderLoadDef->programSize;
	Load_ushort( false );
	varushort = &varGfxPixelShaderLoadDef->loadForRenderer;
	Load_ushort( false );
	if ( varGfxPixelShaderLoadDef->program )
	{
		if ( DB_IsFollowingPtr( varGfxPixelShaderLoadDef->program ) )
		{
			varGfxPixelShaderLoadDef->program = AllocLoad_DWORD();
			DB_RegisterPointerTarget( varGfxPixelShaderLoadDef->program, "u32" );
			varDWORD = varGfxPixelShaderLoadDef->program;
			Load_DWORDArray( true, varGfxPixelShaderLoadDef->programSize );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxPixelShaderLoadDef->program, "u32", varGfxPixelShaderLoadDef->programSize );
		}
	}
	else if ( varGfxPixelShaderLoadDef->programSize )
	{
		DB_Fail( "GfxPixelShaderLoadDef->program is missing" );
	}
}

void Load_MaterialVertexShaderProgram( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialVertexShaderProgram, sizeof( MaterialVertexShaderProgram ) );
	varGfxVertexShaderLoadDef = &varMaterialVertexShaderProgram->loadDef;
	Load_GfxVertexShaderLoadDef( false );
}

void Load_MaterialPixelShaderProgram( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialPixelShaderProgram, sizeof( MaterialPixelShaderProgram ) );
	varGfxPixelShaderLoadDef = &varMaterialPixelShaderProgram->loadDef;
	Load_GfxPixelShaderLoadDef( false );
}

void Load_MaterialVertexShader( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialVertexShader, sizeof( MaterialVertexShader ) );
	varXString = &varMaterialVertexShader->name;
	Load_XString( false );
	varMaterialVertexShaderProgram = &varMaterialVertexShader->prog;
	Load_MaterialVertexShaderProgram( false );
}

MaterialVertexShader * AllocLoad_MaterialVertexShader()
{
	return reinterpret_cast< MaterialVertexShader * >( DB_AllocStreamPos( 3 ) );
}

void Load_MaterialVertexShaderPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMaterialVertexShaderPtr, sizeof( MaterialVertexShader * ) );
	if ( *varMaterialVertexShaderPtr )
	{
		if ( DB_IsFollowingPtr( *varMaterialVertexShaderPtr ) )
		{
			*varMaterialVertexShaderPtr = AllocLoad_MaterialVertexShader();
			DB_RegisterPointerTarget( *varMaterialVertexShaderPtr, "MaterialVertexShader" );
			varMaterialVertexShader = *varMaterialVertexShaderPtr;
			Load_MaterialVertexShader( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varMaterialVertexShaderPtr, "MaterialVertexShader" );
		}
	}
}

void Load_MaterialPixelShader( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialPixelShader, sizeof( MaterialPixelShader ) );
	varXString = &varMaterialPixelShader->name;
	Load_XString( false );
	varMaterialPixelShaderProgram = &varMaterialPixelShader->prog;
	Load_MaterialPixelShaderProgram( false );
}

MaterialPixelShader * AllocLoad_MaterialPixelShader()
{
	return reinterpret_cast< MaterialPixelShader * >( DB_AllocStreamPos( 3 ) );
}

void Load_MaterialPixelShaderPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMaterialPixelShaderPtr, sizeof( MaterialPixelShader * ) );
	if ( *varMaterialPixelShaderPtr )
	{
		if ( DB_IsFollowingPtr( *varMaterialPixelShaderPtr ) )
		{
			*varMaterialPixelShaderPtr = AllocLoad_MaterialPixelShader();
			DB_RegisterPointerTarget( *varMaterialPixelShaderPtr, "MaterialPixelShader" );
			varMaterialPixelShader = *varMaterialPixelShaderPtr;
			Load_MaterialPixelShader( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varMaterialPixelShaderPtr, "MaterialPixelShader" );
		}
	}
}

void Load_MaterialVertexStreamRouting( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialVertexStreamRouting, sizeof( MaterialVertexStreamRouting ) );
	varMaterialStreamRouting = varMaterialVertexStreamRouting->data;
	Load_MaterialStreamRoutingArray( false, 16 );
}

void Load_MaterialVertexDeclaration( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialVertexDeclaration, sizeof( MaterialVertexDeclaration ) );
	varMaterialVertexStreamRouting = &varMaterialVertexDeclaration->routing;
	Load_MaterialVertexStreamRouting( false );
}

void Load_MaterialArgumentCodeConst( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialArgumentCodeConst, sizeof( MaterialArgumentCodeConst ) );
	varUnsignedShort = &varMaterialArgumentCodeConst->index;
	Load_UnsignedShort( false );
}

void Load_MaterialArgumentDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	if ( varMaterialShaderArgument->type == 1 || varMaterialShaderArgument->type == 7 )
	{
		if ( varMaterialArgumentDef->literalConst )
		{
			if ( DB_IsFollowingPtr( varMaterialArgumentDef->literalConst ) )
			{
				varMaterialArgumentDef->literalConst = AllocLoad_float();
				DB_RegisterPointerTarget( varMaterialArgumentDef->literalConst, "f32" );
				varfloat = const_cast< float * >( varMaterialArgumentDef->literalConst );
				Load_floatArray( true, 4 );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varMaterialArgumentDef->literalConst, "f32", 4 );
			}
		}
	}
	else if ( varMaterialShaderArgument->type == 3 || varMaterialShaderArgument->type == 5 )
	{
		varMaterialArgumentCodeConst = &varMaterialArgumentDef->codeConst;
		Load_MaterialArgumentCodeConst( atStreamStart );
	}
	else if ( varMaterialShaderArgument->type == 4 )
	{
		varuint = &varMaterialArgumentDef->codeSampler;
		Load_uint( atStreamStart );
	}
	else
	{
		varuint = &varMaterialArgumentDef->nameHash;
		Load_uint( atStreamStart );
	}
}

void Load_MaterialShaderArgument( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialShaderArgument, sizeof( MaterialShaderArgument ) );
	varUnsignedShort = &varMaterialShaderArgument->type;
	Load_UnsignedShort( false );
	varUnsignedShort = &varMaterialShaderArgument->dest;
	Load_UnsignedShort( false );
	varMaterialArgumentDef = &varMaterialShaderArgument->u;
	Load_MaterialArgumentDef( false );
}

void Load_MaterialShaderArgumentArray( bool atStreamStart, int count )
{
	MaterialShaderArgument *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialShaderArgument, count, sizeof( MaterialShaderArgument ) );
	var = varMaterialShaderArgument;
	for ( i = 0; i < count; ++i )
	{
		varMaterialShaderArgument = var;
		Load_MaterialShaderArgument( false );
		++var;
	}
}

void Load_GfxStateBits( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxStateBits, sizeof( GfxStateBits ) );
	varuint = varGfxStateBits->loadBits;
	Load_uintArray( false, 2 );
}

void Load_GfxStateBitsArray( bool atStreamStart, int count )
{
	GfxStateBits *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxStateBits, count, sizeof( GfxStateBits ) );
	var = varGfxStateBits;
	for ( i = 0; i < count; ++i )
	{
		varGfxStateBits = var;
		Load_GfxStateBits( false );
		++var;
	}
}

MaterialVertexDeclaration * AllocLoad_MaterialVertexDeclaration()
{
	return reinterpret_cast< MaterialVertexDeclaration * >( DB_AllocStreamPos( 3 ) );
}

MaterialShaderArgument * AllocLoad_MaterialShaderArgument()
{
	return reinterpret_cast< MaterialShaderArgument * >( DB_AllocStreamPos( 3 ) );
}

void Load_MaterialPass( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMaterialPass, sizeof( MaterialPass ) );
	if ( varMaterialPass->vertexDecl )
	{
		if ( DB_IsFollowingPtr( varMaterialPass->vertexDecl ) )
		{
			varMaterialPass->vertexDecl = AllocLoad_MaterialVertexDeclaration();
			DB_RegisterPointerTarget( varMaterialPass->vertexDecl, "MaterialVertexDeclaration" );
			varMaterialVertexDeclaration = varMaterialPass->vertexDecl;
			Load_MaterialVertexDeclaration( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varMaterialPass->vertexDecl, "MaterialVertexDeclaration" );
		}
	}
	varMaterialVertexShaderPtr = &varMaterialPass->vertexShader;
	Load_MaterialVertexShaderPtr( false );
	varMaterialPixelShaderPtr = &varMaterialPass->pixelShader;
	Load_MaterialPixelShaderPtr( false );
	if ( varMaterialPass->args )
	{
		if ( DB_IsFollowingPtr( varMaterialPass->args ) )
		{
			varMaterialPass->args = AllocLoad_MaterialShaderArgument();
			DB_RegisterPointerTarget( varMaterialPass->args, "MaterialShaderArgument" );
			varMaterialShaderArgument = varMaterialPass->args;
			Load_MaterialShaderArgumentArray( true, varMaterialPass->perPrimArgCount + varMaterialPass->perObjArgCount + varMaterialPass->stableArgCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varMaterialPass->args, "MaterialShaderArgument", varMaterialPass->perPrimArgCount + varMaterialPass->perObjArgCount + varMaterialPass->stableArgCount );
		}
	}
	else if ( varMaterialPass->perPrimArgCount + varMaterialPass->perObjArgCount + varMaterialPass->stableArgCount )
	{
		DB_Fail( "MaterialPass->args is missing" );
	}
}

void Load_MaterialPassArray( bool atStreamStart, int count )
{
	MaterialPass *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialPass, count, sizeof( MaterialPass ) );
	var = varMaterialPass;
	for ( i = 0; i < count; ++i )
	{
		varMaterialPass = var;
		Load_MaterialPass( false );
		++var;
	}
}

void Load_MaterialTechnique( bool atStreamStart )
{
	if ( !atStreamStart )
		DB_Fail( "expected atStreamStart in Load_MaterialTechnique" );
	Load_Stream( true, varMaterialTechnique, 8 );
	varMaterialPass = varMaterialTechnique->passArray;
	Load_MaterialPassArray( true, varMaterialTechnique->passCount );
	varUnsignedShort = &varMaterialTechnique->flags;
	Load_UnsignedShort( false );
	varUnsignedShort = &varMaterialTechnique->passCount;
	Load_UnsignedShort( false );
	varXString = &varMaterialTechnique->name;
	Load_XString( false );
}

void Load_MaterialConstantDef( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialConstantDef, sizeof( MaterialConstantDef ) );
	varuint = &varMaterialConstantDef->nameHash;
	Load_uint( false );
	varvec4_t = &varMaterialConstantDef->literal;
	Load_vec4_t( false );
}

void Load_MaterialConstantDefArray( bool atStreamStart, int count )
{
	MaterialConstantDef *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialConstantDef, count, sizeof( MaterialConstantDef ) );
	var = varMaterialConstantDef;
	for ( i = 0; i < count; ++i )
	{
		varMaterialConstantDef = var;
		Load_MaterialConstantDef( false );
		++var;
	}
}

MaterialTechnique * AllocLoad_MaterialTechnique()
{
	return reinterpret_cast< MaterialTechnique * >( DB_AllocStreamPos( 3 ) );
}

void Load_MaterialTechniquePtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMaterialTechniquePtr, sizeof( MaterialTechnique * ) );
	if ( *varMaterialTechniquePtr )
	{
		if ( DB_IsFollowingPtr( *varMaterialTechniquePtr ) )
		{
			*varMaterialTechniquePtr = AllocLoad_MaterialTechnique();
			DB_RegisterPointerTarget( *varMaterialTechniquePtr, "MaterialTechnique" );
			varMaterialTechnique = *varMaterialTechniquePtr;
			Load_MaterialTechnique( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varMaterialTechniquePtr, "MaterialTechnique" );
		}
	}
}

void Load_MaterialTechniquePtrArray( bool atStreamStart, int count )
{
	MaterialTechnique * *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialTechniquePtr, count, sizeof( MaterialTechnique * ) );
	var = varMaterialTechniquePtr;
	for ( i = 0; i < count; ++i )
	{
		varMaterialTechniquePtr = var;
		Load_MaterialTechniquePtr( false );
		++var;
	}
}

void Load_MaterialTechniqueSet( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_TECHNIQUE_SET, varMaterialTechniqueSet );
	Load_Stream( atStreamStart, varMaterialTechniqueSet, sizeof( MaterialTechniqueSet ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varMaterialTechniqueSet->name;
	Load_XString( false );
	varMaterialTechniquePtr = varMaterialTechniqueSet->techniques;
	Load_MaterialTechniquePtrArray( false, 34 );
	DB_PopStreamPos();
}

MaterialTechniqueSet * AllocLoad_MaterialTechniqueSet()
{
	return reinterpret_cast< MaterialTechniqueSet * >( DB_AllocStreamPos( 3 ) );
}

void Load_MaterialTechniqueSetPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMaterialTechniqueSetPtr, sizeof( MaterialTechniqueSet * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varMaterialTechniqueSetPtr )
	{
		if ( DB_IsFollowingPtr( *varMaterialTechniqueSetPtr ) || DB_IsInsertedPtr( *varMaterialTechniqueSetPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varMaterialTechniqueSetPtr );
			*varMaterialTechniqueSetPtr = AllocLoad_MaterialTechniqueSet();
			varMaterialTechniqueSet = *varMaterialTechniqueSetPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varMaterialTechniqueSetPtr ) );
				DB_RegisterAliasSlot( insertSlot, "MaterialTechniqueSet" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varMaterialTechniqueSetPtr ) ), "MaterialTechniqueSet" );
			}
			Load_MaterialTechniqueSet( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varMaterialTechniqueSetPtr, "MaterialTechniqueSet" );
		}
	}
	DB_PopStreamPos();
}

void Load_MaterialTextureDefInfo( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	if ( varMaterialTextureDef->semantic == 11 )
	{
		if ( varMaterialTextureDefInfo->water )
		{
			if ( DB_IsFollowingPtr( varMaterialTextureDefInfo->water ) )
			{
				varMaterialTextureDefInfo->water = AllocLoad_water_t();
				DB_RegisterPointerTarget( varMaterialTextureDefInfo->water, "water_t" );
				varwater_t = varMaterialTextureDefInfo->water;
				Load_water_t( true );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varMaterialTextureDefInfo->water, "water_t" );
			}
		}
	}
	else
	{
		varGfxImagePtr = &varMaterialTextureDefInfo->image;
		Load_GfxImagePtr( atStreamStart );
	}
}

void Load_MaterialTextureDef( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialTextureDef, sizeof( MaterialTextureDef ) );
	varuint = &varMaterialTextureDef->nameHash;
	Load_uint( false );
	varMaterialTextureDefInfo = &varMaterialTextureDef->u;
	Load_MaterialTextureDefInfo( false );
}

void Load_MaterialTextureDefArray( bool atStreamStart, int count )
{
	MaterialTextureDef *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialTextureDef, count, sizeof( MaterialTextureDef ) );
	var = varMaterialTextureDef;
	for ( i = 0; i < count; ++i )
	{
		varMaterialTextureDef = var;
		Load_MaterialTextureDef( false );
		++var;
	}
}

GfxStateBits * AllocLoad_GfxStateBits()
{
	return reinterpret_cast< GfxStateBits * >( DB_AllocStreamPos( 3 ) );
}

MaterialConstantDef * AllocLoad_MaterialConstantDef()
{
	return reinterpret_cast< MaterialConstantDef * >( DB_AllocStreamPos( 15 ) );
}

MaterialTextureDef * AllocLoad_MaterialTextureDef()
{
	return reinterpret_cast< MaterialTextureDef * >( DB_AllocStreamPos( 3 ) );
}

void Load_Material( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_MATERIAL, varMaterial );
	Load_Stream( atStreamStart, varMaterial, sizeof( Material ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varMaterialInfo = &varMaterial->info;
	Load_MaterialInfo( false );
	varMaterialTechniqueSetPtr = &varMaterial->techniqueSet;
	Load_MaterialTechniqueSetPtr( false );
	if ( varMaterial->textureTable )
	{
		if ( DB_IsFollowingPtr( varMaterial->textureTable ) )
		{
			varMaterial->textureTable = AllocLoad_MaterialTextureDef();
			DB_RegisterPointerTarget( varMaterial->textureTable, "MaterialTextureDef" );
			varMaterialTextureDef = varMaterial->textureTable;
			Load_MaterialTextureDefArray( true, varMaterial->textureCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varMaterial->textureTable, "MaterialTextureDef", varMaterial->textureCount );
		}
	}
	else if ( varMaterial->textureCount )
	{
		DB_Fail( "Material->textureTable is missing" );
	}
	if ( varMaterial->constantTable )
	{
		if ( DB_IsFollowingPtr( varMaterial->constantTable ) )
		{
			varMaterial->constantTable = AllocLoad_MaterialConstantDef();
			DB_RegisterPointerTarget( varMaterial->constantTable, "MaterialConstantDef" );
			varMaterialConstantDef = varMaterial->constantTable;
			Load_MaterialConstantDefArray( true, varMaterial->constantCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varMaterial->constantTable, "MaterialConstantDef", varMaterial->constantCount );
		}
	}
	else if ( varMaterial->constantCount )
	{
		DB_Fail( "Material->constantTable is missing" );
	}
	if ( varMaterial->stateBitsTable )
	{
		if ( DB_IsFollowingPtr( varMaterial->stateBitsTable ) )
		{
			varMaterial->stateBitsTable = AllocLoad_GfxStateBits();
			DB_RegisterPointerTarget( varMaterial->stateBitsTable, "GfxStateBits" );
			varGfxStateBits = varMaterial->stateBitsTable;
			Load_GfxStateBitsArray( true, varMaterial->stateBitsCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varMaterial->stateBitsTable, "GfxStateBits", varMaterial->stateBitsCount );
		}
	}
	else if ( varMaterial->stateBitsCount )
	{
		DB_Fail( "Material->stateBitsTable is missing" );
	}
	DB_PopStreamPos();
}

Material * AllocLoad_Material()
{
	return reinterpret_cast< Material * >( DB_AllocStreamPos( 3 ) );
}

void Load_MaterialHandle( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varMaterialHandle, sizeof( Material * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varMaterialHandle )
	{
		if ( DB_IsFollowingPtr( *varMaterialHandle ) || DB_IsInsertedPtr( *varMaterialHandle ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varMaterialHandle );
			*varMaterialHandle = AllocLoad_Material();
			varMaterial = *varMaterialHandle;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varMaterialHandle ) );
				DB_RegisterAliasSlot( insertSlot, "Material" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varMaterialHandle ) ), "Material" );
			}
			Load_Material( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varMaterialHandle, "Material" );
		}
	}
	DB_PopStreamPos();
}

void Load_MaterialHandleArray( bool atStreamStart, int count )
{
	Material * *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialHandle, count, sizeof( Material * ) );
	var = varMaterialHandle;
	for ( i = 0; i < count; ++i )
	{
		varMaterialHandle = var;
		Load_MaterialHandle( false );
		++var;
	}
}

MaterialStreamRouting * AllocLoad_MaterialStreamRouting()
{
	return reinterpret_cast< MaterialStreamRouting * >( DB_AllocStreamPos( 0 ) );
}

GfxVertexShaderLoadDef * AllocLoad_GfxVertexShaderLoadDef()
{
	return reinterpret_cast< GfxVertexShaderLoadDef * >( DB_AllocStreamPos( 3 ) );
}

GfxPixelShaderLoadDef * AllocLoad_GfxPixelShaderLoadDef()
{
	return reinterpret_cast< GfxPixelShaderLoadDef * >( DB_AllocStreamPos( 3 ) );
}

MaterialVertexShaderProgram * AllocLoad_MaterialVertexShaderProgram()
{
	return reinterpret_cast< MaterialVertexShaderProgram * >( DB_AllocStreamPos( 3 ) );
}

MaterialPixelShaderProgram * AllocLoad_MaterialPixelShaderProgram()
{
	return reinterpret_cast< MaterialPixelShaderProgram * >( DB_AllocStreamPos( 3 ) );
}

MaterialVertexShader * * AllocLoad_MaterialVertexShaderPtr()
{
	return reinterpret_cast< MaterialVertexShader * * >( DB_AllocStreamPos( 3 ) );
}

MaterialPixelShader * * AllocLoad_MaterialPixelShaderPtr()
{
	return reinterpret_cast< MaterialPixelShader * * >( DB_AllocStreamPos( 3 ) );
}

MaterialVertexStreamRouting * AllocLoad_MaterialVertexStreamRouting()
{
	return reinterpret_cast< MaterialVertexStreamRouting * >( DB_AllocStreamPos( 3 ) );
}

MaterialArgumentCodeConst * AllocLoad_MaterialArgumentCodeConst()
{
	return reinterpret_cast< MaterialArgumentCodeConst * >( DB_AllocStreamPos( 3 ) );
}

MaterialPass * AllocLoad_MaterialPass()
{
	return reinterpret_cast< MaterialPass * >( DB_AllocStreamPos( 3 ) );
}

MaterialTechnique * * AllocLoad_MaterialTechniquePtr()
{
	return reinterpret_cast< MaterialTechnique * * >( DB_AllocStreamPos( 3 ) );
}

MaterialTechniqueSet * * AllocLoad_MaterialTechniqueSetPtr()
{
	return reinterpret_cast< MaterialTechniqueSet * * >( DB_AllocStreamPos( 3 ) );
}

Material * * AllocLoad_MaterialHandle()
{
	return reinterpret_cast< Material * * >( DB_AllocStreamPos( 3 ) );
}

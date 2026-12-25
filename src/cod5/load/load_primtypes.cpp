/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_qboolean( bool atStreamStart )
{
	Load_Stream( atStreamStart, varqboolean, sizeof( qboolean ) );
	varint = reinterpret_cast< int * >( varqboolean );
	Load_int( false );
}

void Load_unsigned( bool atStreamStart )
{
	Load_Stream( atStreamStart, varunsigned, sizeof( unsigned int ) );
}

void Load_uint32_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varuint32_t, sizeof( uint32_t ) );
}

void Load_unsignedArray( bool atStreamStart, int count )
{
	unsigned int *var;
	int i;
	Load_StreamArray( atStreamStart, varunsigned, count, sizeof( unsigned int ) );
	var = varunsigned;
	for ( i = 0; i < count; ++i )
	{
		varunsigned = var;
		Load_unsigned( false );
		++var;
	}
}

void Load_uint32_tArray( bool atStreamStart, int count )
{
	uint32_t *var;
	int i;
	Load_StreamArray( atStreamStart, varuint32_t, count, sizeof( uint32_t ) );
	var = varuint32_t;
	for ( i = 0; i < count; ++i )
	{
		varuint32_t = var;
		Load_uint32_t( false );
		++var;
	}
}

void Load_int16_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varint16_t, sizeof( int16_t ) );
}

void Load_int16_tArray( bool atStreamStart, int count )
{
	int16_t *var;
	int i;
	Load_StreamArray( atStreamStart, varint16_t, count, sizeof( int16_t ) );
	var = varint16_t;
	for ( i = 0; i < count; ++i )
	{
		varint16_t = var;
		Load_int16_t( false );
		++var;
	}
}

void Load_int( bool atStreamStart )
{
	Load_Stream( atStreamStart, varint, sizeof( int ) );
}

void Load_intArray( bool atStreamStart, int count )
{
	int *var;
	int i;
	Load_StreamArray( atStreamStart, varint, count, sizeof( int ) );
	var = varint;
	for ( i = 0; i < count; ++i )
	{
		varint = var;
		Load_int( false );
		++var;
	}
}

void Load_DWORD( bool atStreamStart )
{
	Load_Stream( atStreamStart, varDWORD, sizeof( unsigned int ) );
}

void Load_DWORDArray( bool atStreamStart, int count )
{
	unsigned int *var;
	int i;
	Load_StreamArray( atStreamStart, varDWORD, count, sizeof( unsigned int ) );
	var = varDWORD;
	for ( i = 0; i < count; ++i )
	{
		varDWORD = var;
		Load_DWORD( false );
		++var;
	}
}

void Load_uint( bool atStreamStart )
{
	Load_Stream( atStreamStart, varuint, sizeof( uint ) );
}

void Load_uintArray( bool atStreamStart, int count )
{
	uint *var;
	int i;
	Load_StreamArray( atStreamStart, varuint, count, sizeof( uint ) );
	var = varuint;
	for ( i = 0; i < count; ++i )
	{
		varuint = var;
		Load_uint( false );
		++var;
	}
}

void Load_float( bool atStreamStart )
{
	Load_Stream( atStreamStart, varfloat, sizeof( float ) );
}

void Load_floatArray( bool atStreamStart, int count )
{
	float *var;
	int i;
	Load_StreamArray( atStreamStart, varfloat, count, sizeof( float ) );
	var = varfloat;
	for ( i = 0; i < count; ++i )
	{
		varfloat = var;
		Load_float( false );
		++var;
	}
}

void Load_vec_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varvec_t, sizeof( vec_t ) );
	varfloat = reinterpret_cast< float * >( varvec_t );
	Load_float( false );
}

void Load_vec2_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varvec2_t, sizeof( vec2_t ) );
	varfloat = *varvec2_t;
	Load_floatArray( false, 2 );
}

void Load_vec2_tArray( bool atStreamStart, int count )
{
	vec2_t *var;
	int i;
	Load_StreamArray( atStreamStart, varvec2_t, count, sizeof( vec2_t ) );
	var = varvec2_t;
	for ( i = 0; i < count; ++i )
	{
		varvec2_t = var;
		Load_vec2_t( false );
		++var;
	}
}

void Load_vec4_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varvec4_t, sizeof( vec4_t ) );
	varfloat = *varvec4_t;
	Load_floatArray( false, 4 );
}

void Load_vec3_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varvec3_t, sizeof( vec3_t ) );
	varfloat = *varvec3_t;
	Load_floatArray( false, 3 );
}

void Load_vec3_tArray( bool atStreamStart, int count )
{
	vec3_t *var;
	int i;
	Load_StreamArray( atStreamStart, varvec3_t, count, sizeof( vec3_t ) );
	var = varvec3_t;
	for ( i = 0; i < count; ++i )
	{
		varvec3_t = var;
		Load_vec3_t( false );
		++var;
	}
}

void Load_vec4_tArray( bool atStreamStart, int count )
{
	vec4_t *var;
	int i;
	Load_StreamArray( atStreamStart, varvec4_t, count, sizeof( vec4_t ) );
	var = varvec4_t;
	for ( i = 0; i < count; ++i )
	{
		varvec4_t = var;
		Load_vec4_t( false );
		++var;
	}
}

void Load_shared_vec3_t( bool atStreamStart )
{
	DB_RegisterPointerTarget( varshared_vec3_t, "vec3_t" );
	Load_Stream( atStreamStart, varshared_vec3_t, sizeof( shared_vec3_t ) );
	varfloat = *varshared_vec3_t;
	Load_floatArray( false, 3 );
}

void Load_shared_vec3_tArray( bool atStreamStart, int count )
{
	shared_vec3_t *var;
	int i;
	Load_StreamArray( atStreamStart, varshared_vec3_t, count, sizeof( shared_vec3_t ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varshared_vec3_t[i], "vec3_t" );
	}
	var = varshared_vec3_t;
	for ( i = 0; i < count; ++i )
	{
		varshared_vec3_t = var;
		Load_shared_vec3_t( false );
		++var;
	}
}

void Load_short( bool atStreamStart )
{
	Load_Stream( atStreamStart, varshort, sizeof( short ) );
}

void Load_shortArray( bool atStreamStart, int count )
{
	short *var;
	int i;
	Load_StreamArray( atStreamStart, varshort, count, sizeof( short ) );
	var = varshort;
	for ( i = 0; i < count; ++i )
	{
		varshort = var;
		Load_short( false );
		++var;
	}
}

void Load_uint16_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varuint16_t, sizeof( uint16_t ) );
}

void Load_uint16_tArray( bool atStreamStart, int count )
{
	uint16_t *var;
	int i;
	Load_StreamArray( atStreamStart, varuint16_t, count, sizeof( uint16_t ) );
	var = varuint16_t;
	for ( i = 0; i < count; ++i )
	{
		varuint16_t = var;
		Load_uint16_t( false );
		++var;
	}
}

void Load_ushort( bool atStreamStart )
{
	Load_Stream( atStreamStart, varushort, sizeof( ushort ) );
}

void Load_ushortArray( bool atStreamStart, int count )
{
	ushort *var;
	int i;
	Load_StreamArray( atStreamStart, varushort, count, sizeof( ushort ) );
	var = varushort;
	for ( i = 0; i < count; ++i )
	{
		varushort = var;
		Load_ushort( false );
		++var;
	}
}

void Load_XQuat2( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXQuat2, sizeof( XQuat2 ) );
	varshort = *varXQuat2;
	Load_shortArray( false, 2 );
}

void Load_XQuat2Array( bool atStreamStart, int count )
{
	XQuat2 *var;
	int i;
	Load_StreamArray( atStreamStart, varXQuat2, count, sizeof( XQuat2 ) );
	var = varXQuat2;
	for ( i = 0; i < count; ++i )
	{
		varXQuat2 = var;
		Load_XQuat2( false );
		++var;
	}
}

void Load_UnsignedShort( bool atStreamStart )
{
	Load_Stream( atStreamStart, varUnsignedShort, sizeof( UnsignedShort ) );
}

void Load_UnsignedShortArray( bool atStreamStart, int count )
{
	UnsignedShort *var;
	int i;
	Load_StreamArray( atStreamStart, varUnsignedShort, count, sizeof( UnsignedShort ) );
	var = varUnsignedShort;
	for ( i = 0; i < count; ++i )
	{
		varUnsignedShort = var;
		Load_UnsignedShort( false );
		++var;
	}
}

void Load_ScriptString( bool atStreamStart )
{
	Load_Stream( atStreamStart, varScriptString, sizeof( ScriptString ) );
	Load_ScriptStringCustom( varScriptString );
}

void Load_ScriptStringArray( bool atStreamStart, int count )
{
	ScriptString *var;
	int i;
	Load_StreamArray( atStreamStart, varScriptString, count, sizeof( ScriptString ) );
	var = varScriptString;
	for ( i = 0; i < count; ++i )
	{
		varScriptString = var;
		Load_ScriptString( false );
		++var;
	}
}

ConstChar * AllocLoad_ConstChar()
{
	return reinterpret_cast< ConstChar * >( DB_AllocStreamPos( 0 ) );
}

void Load_ConstCharArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varConstChar, count, sizeof( ConstChar ) );
}

void Load_PackedUnitVec( bool atStreamStart )
{
	varuint = &varPackedUnitVec->packed;
	Load_uint( atStreamStart );
}

void Load_TempStringArray( bool atStreamStart, int count )
{
	TempString *var;
	int i;
	Load_StreamArray( atStreamStart, varTempString, count, sizeof( TempString ) );
	var = varTempString;
	for ( i = 0; i < count; ++i )
	{
		varTempString = var;
		Load_TempString( false );
		++var;
	}
}

void Load_XStringArray( bool atStreamStart, int count )
{
	XString *var;
	int i;
	Load_StreamArray( atStreamStart, varXString, count, sizeof( XString ) );
	var = varXString;
	for ( i = 0; i < count; ++i )
	{
		varXString = var;
		Load_XString( false );
		++var;
	}
}

XString * AllocLoad_XString()
{
	return reinterpret_cast< XString * >( DB_AllocStreamPos( 3 ) );
}

void Load_XStringPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXStringPtr, sizeof( XString * ) );
	if ( *varXStringPtr )
	{
		if ( DB_IsFollowingPtr( *varXStringPtr ) )
		{
			*varXStringPtr = AllocLoad_XString();
			DB_RegisterPointerTarget( *varXStringPtr, "XString" );
			varXString = *varXStringPtr;
			Load_XString( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varXStringPtr, "XString" );
		}
	}
}

TempString * AllocLoad_TempString()
{
	return reinterpret_cast< TempString * >( DB_AllocStreamPos( 3 ) );
}

void Load_ScriptStringList( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varScriptStringList, sizeof( ScriptStringList ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varint = &varScriptStringList->count;
	Load_int( false );
	if ( varScriptStringList->strings )
	{
		if ( DB_IsFollowingPtr( varScriptStringList->strings ) )
		{
			varScriptStringList->strings = AllocLoad_TempString();
			DB_RegisterPointerTarget( varScriptStringList->strings, "TempString" );
			varTempString = varScriptStringList->strings;
			Load_TempStringArray( true, varScriptStringList->count );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varScriptStringList->strings, "TempString", varScriptStringList->count );
		}
	}
	else if ( varScriptStringList->count )
	{
		DB_Fail( "ScriptStringList->strings is missing" );
	}
	DB_PopStreamPos();
}

void Load_complex_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varcomplex_t, sizeof( complex_t ) );
	varfloat = &varcomplex_t->real;
	Load_float( false );
	varfloat = &varcomplex_t->imag;
	Load_float( false );
}

void Load_complex_tArray( bool atStreamStart, int count )
{
	complex_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcomplex_t, count, sizeof( complex_t ) );
	var = varcomplex_t;
	for ( i = 0; i < count; ++i )
	{
		varcomplex_t = var;
		Load_complex_t( false );
		++var;
	}
}

void Load_dmaterial_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, vardmaterial_t, sizeof( dmaterial_t ) );
	varint = &vardmaterial_t->surfaceFlags;
	Load_int( false );
	varint = &vardmaterial_t->contentFlags;
	Load_int( false );
}

void Load_dmaterial_tArray( bool atStreamStart, int count )
{
	dmaterial_t *var;
	int i;
	Load_StreamArray( atStreamStart, vardmaterial_t, count, sizeof( dmaterial_t ) );
	var = vardmaterial_t;
	for ( i = 0; i < count; ++i )
	{
		vardmaterial_t = var;
		Load_dmaterial_t( false );
		++var;
	}
}

void Load_PackedTexCoords( bool atStreamStart )
{
	Load_Stream( atStreamStart, varPackedTexCoords, sizeof( PackedTexCoords ) );
	varuint = reinterpret_cast< uint * >( varPackedTexCoords );
	Load_uint( false );
}

void Load_MaterialInfo( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialInfo, sizeof( MaterialInfo ) );
	varXString = &varMaterialInfo->name;
	Load_XString( false );
	varuint32_t = &varMaterialInfo->surfaceTypeBits;
	Load_uint32_t( false );
	varuint32_t = &varMaterialInfo->layeredSurfaceTypes;
	Load_uint32_t( false );
}

void Load_GfxWorldVertex( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxWorldVertex, sizeof( GfxWorldVertex ) );
	varvec3_t = &varGfxWorldVertex->xyz;
	Load_vec3_t( false );
	varfloat = &varGfxWorldVertex->binormalSign;
	Load_float( false );
	varvec2_t = &varGfxWorldVertex->texCoord;
	Load_vec2_t( false );
	varvec2_t = &varGfxWorldVertex->lmapCoord;
	Load_vec2_t( false );
	varPackedUnitVec = &varGfxWorldVertex->normal;
	Load_PackedUnitVec( false );
	varPackedUnitVec = &varGfxWorldVertex->tangent;
	Load_PackedUnitVec( false );
}

void Load_GfxWorldVertex0( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxWorldVertex0, sizeof( GfxWorldVertex0 ) );
	varGfxWorldVertex = varGfxWorldVertex0;
	Load_GfxWorldVertex( false );
}

void Load_GfxWorldVertex0Array( bool atStreamStart, int count )
{
	GfxWorldVertex0 *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxWorldVertex0, count, sizeof( GfxWorldVertex0 ) );
	var = varGfxWorldVertex0;
	for ( i = 0; i < count; ++i )
	{
		varGfxWorldVertex0 = var;
		Load_GfxWorldVertex0( false );
		++var;
	}
}

void Load_GfxPackedVertex( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxPackedVertex, sizeof( GfxPackedVertex ) );
	varvec3_t = &varGfxPackedVertex->xyz;
	Load_vec3_t( false );
	varfloat = &varGfxPackedVertex->binormalSign;
	Load_float( false );
	varPackedTexCoords = &varGfxPackedVertex->texCoord;
	Load_PackedTexCoords( false );
	varPackedUnitVec = &varGfxPackedVertex->normal;
	Load_PackedUnitVec( false );
	varPackedUnitVec = &varGfxPackedVertex->tangent;
	Load_PackedUnitVec( false );
}

void Load_GfxPackedVertex0( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxPackedVertex0, sizeof( GfxPackedVertex0 ) );
	varGfxPackedVertex = varGfxPackedVertex0;
	Load_GfxPackedVertex( false );
}

void Load_GfxPackedVertex0Array( bool atStreamStart, int count )
{
	GfxPackedVertex0 *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxPackedVertex0, count, sizeof( GfxPackedVertex0 ) );
	var = varGfxPackedVertex0;
	for ( i = 0; i < count; ++i )
	{
		varGfxPackedVertex0 = var;
		Load_GfxPackedVertex0( false );
		++var;
	}
}

void Load_GfxPlacement( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxPlacement, sizeof( GfxPlacement ) );
	varvec4_t = &varGfxPlacement->quat;
	Load_vec4_t( false );
	varvec3_t = &varGfxPlacement->origin;
	Load_vec3_t( false );
}

void Load_GfxPackedPlacement( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxPackedPlacement, sizeof( GfxScaledPlacement ) );
	varvec3_t = &varGfxPackedPlacement->origin;
	Load_vec3_t( false );
	varvec3_t = varGfxPackedPlacement->axis;
	Load_vec3_tArray( false, 3 );
	varfloat = &varGfxPackedPlacement->scale;
	Load_float( false );
}

void Load_GfxBrushModel( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxBrushModel, sizeof( GfxBrushModel ) );
	varvec3_t = varGfxBrushModel->bounds;
	Load_vec3_tArray( false, 2 );
	varuint = &varGfxBrushModel->surfaceCount;
	Load_uint( false );
	varuint = &varGfxBrushModel->startSurfIndex;
	Load_uint( false );
}

void Load_GfxBrushModelArray( bool atStreamStart, int count )
{
	GfxBrushModel *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxBrushModel, count, sizeof( GfxBrushModel ) );
	var = varGfxBrushModel;
	for ( i = 0; i < count; ++i )
	{
		varGfxBrushModel = var;
		Load_GfxBrushModel( false );
		++var;
	}
}

byte * AllocLoad_byte()
{
	return reinterpret_cast< byte * >( DB_AllocStreamPos( 0 ) );
}

void Load_byteArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varbyte, count, sizeof( byte ) );
}

ushort * AllocLoad_ushort()
{
	return reinterpret_cast< ushort * >( DB_AllocStreamPos( 1 ) );
}

ByteVec * AllocLoad_ByteVec()
{
	return reinterpret_cast< ByteVec * >( DB_AllocStreamPos( 0 ) );
}

void Load_ByteVecArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varByteVec, count, sizeof( ByteVec ) );
}

unsigned int * AllocLoad_DWORD()
{
	return reinterpret_cast< unsigned int * >( DB_AllocStreamPos( 3 ) );
}

float * AllocLoad_float()
{
	return reinterpret_cast< float * >( DB_AllocStreamPos( 3 ) );
}

GfxPackedVertex0 * AllocLoad_GfxPackedVertex0()
{
	return reinterpret_cast< GfxPackedVertex0 * >( DB_AllocStreamPos( 15 ) );
}

shared_vec3_t * AllocLoad_shared_vec3_t()
{
	return reinterpret_cast< shared_vec3_t * >( DB_AllocStreamPos( 3 ) );
}

vec3_t * AllocLoad_vec3_t()
{
	return reinterpret_cast< vec3_t * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldVertex0 * AllocLoad_GfxWorldVertex0()
{
	return reinterpret_cast< GfxWorldVertex0 * >( DB_AllocStreamPos( 3 ) );
}

vec4_t * AllocLoad_vec4_t()
{
	return reinterpret_cast< vec4_t * >( DB_AllocStreamPos( 3 ) );
}

unsigned char * AllocLoad_raw_byte16()
{
	return reinterpret_cast< unsigned char * >( DB_AllocStreamPos( 15 ) );
}

void Load_raw_byte16Array( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varraw_byte16, count, sizeof( unsigned char ) );
}

unsigned int * AllocLoad_raw_uint()
{
	return reinterpret_cast< unsigned int * >( DB_AllocStreamPos( 3 ) );
}

void Load_raw_uintArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varraw_uint, count, sizeof( unsigned int ) );
}

char * AllocLoad_char()
{
	return reinterpret_cast< char * >( DB_AllocStreamPos( 0 ) );
}

void Load_charArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varchar, count, sizeof( char ) );
}

void Load_char( bool atStreamStart )
{
	Load_Stream( atStreamStart, varchar, sizeof( char ) );
}

void Load_byte( bool atStreamStart )
{
	Load_Stream( atStreamStart, varbyte, sizeof( byte ) );
}

void Load_ConstChar( bool atStreamStart )
{
	Load_Stream( atStreamStart, varConstChar, sizeof( ConstChar ) );
}

int * AllocLoad_int()
{
	return reinterpret_cast< int * >( DB_AllocStreamPos( 3 ) );
}

unsigned int * AllocLoad_unsigned()
{
	return reinterpret_cast< unsigned int * >( DB_AllocStreamPos( 3 ) );
}

uint * AllocLoad_uint()
{
	return reinterpret_cast< uint * >( DB_AllocStreamPos( 3 ) );
}

uint32_t * AllocLoad_uint32_t()
{
	return reinterpret_cast< uint32_t * >( DB_AllocStreamPos( 3 ) );
}

unsigned char * AllocLoad_raw_byte()
{
	return reinterpret_cast< unsigned char * >( DB_AllocStreamPos( 0 ) );
}

void Load_raw_byteArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varraw_byte, count, sizeof( unsigned char ) );
}

unsigned int * AllocLoad_raw_uint128()
{
	return reinterpret_cast< unsigned int * >( DB_AllocStreamPos( 127 ) );
}

void Load_raw_uint128Array( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varraw_uint128, count, sizeof( unsigned int ) );
}

vec2_t * AllocLoad_vec2_t()
{
	return reinterpret_cast< vec2_t * >( DB_AllocStreamPos( 3 ) );
}

short * AllocLoad_short()
{
	return reinterpret_cast< short * >( DB_AllocStreamPos( 1 ) );
}

int16_t * AllocLoad_int16_t()
{
	return reinterpret_cast< int16_t * >( DB_AllocStreamPos( 1 ) );
}

XQuat2 * AllocLoad_XQuat2()
{
	return reinterpret_cast< XQuat2 * >( DB_AllocStreamPos( 1 ) );
}

UnsignedShort * AllocLoad_UnsignedShort()
{
	return reinterpret_cast< UnsignedShort * >( DB_AllocStreamPos( 1 ) );
}

void Load_ByteVec( bool atStreamStart )
{
	Load_Stream( atStreamStart, varByteVec, sizeof( ByteVec ) );
}

ScriptString * AllocLoad_ScriptString()
{
	return reinterpret_cast< ScriptString * >( DB_AllocStreamPos( 1 ) );
}

XString * * AllocLoad_XStringPtr()
{
	return reinterpret_cast< XString * * >( DB_AllocStreamPos( 3 ) );
}

ScriptStringList * AllocLoad_ScriptStringList()
{
	return reinterpret_cast< ScriptStringList * >( DB_AllocStreamPos( 3 ) );
}

complex_t * AllocLoad_complex_t()
{
	return reinterpret_cast< complex_t * >( DB_AllocStreamPos( 3 ) );
}

dmaterial_t * AllocLoad_dmaterial_t()
{
	return reinterpret_cast< dmaterial_t * >( DB_AllocStreamPos( 3 ) );
}

MaterialInfo * AllocLoad_MaterialInfo()
{
	return reinterpret_cast< MaterialInfo * >( DB_AllocStreamPos( 3 ) );
}

uint16_t * AllocLoad_uint16_t()
{
	return reinterpret_cast< uint16_t * >( DB_AllocStreamPos( 1 ) );
}

GfxWorldVertex * AllocLoad_GfxWorldVertex()
{
	return reinterpret_cast< GfxWorldVertex * >( DB_AllocStreamPos( 3 ) );
}

GfxPackedVertex * AllocLoad_GfxPackedVertex()
{
	return reinterpret_cast< GfxPackedVertex * >( DB_AllocStreamPos( 3 ) );
}

GfxPlacement * AllocLoad_GfxPlacement()
{
	return reinterpret_cast< GfxPlacement * >( DB_AllocStreamPos( 3 ) );
}

GfxScaledPlacement * AllocLoad_GfxPackedPlacement()
{
	return reinterpret_cast< GfxScaledPlacement * >( DB_AllocStreamPos( 3 ) );
}

GfxBrushModel * AllocLoad_GfxBrushModel()
{
	return reinterpret_cast< GfxBrushModel * >( DB_AllocStreamPos( 3 ) );
}

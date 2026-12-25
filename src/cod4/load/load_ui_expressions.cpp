/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_operandInternalDataUnion( bool atStreamStart )
{
	if ( varOperand->dataType == VAL_INT )
	{
		varint = &varoperandInternalDataUnion->intVal;
		Load_int( atStreamStart );
	}
	else if ( varOperand->dataType == VAL_FLOAT )
	{
		varfloat = &varoperandInternalDataUnion->floatVal;
		Load_float( atStreamStart );
	}
	else if ( varOperand->dataType == VAL_STRING )
	{
		varXString = &varoperandInternalDataUnion->string;
		Load_XString( atStreamStart );
	}
}

void Load_operandDataType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varoperandDataType, sizeof( expDataType ) );
	varint = reinterpret_cast< int * >( varoperandDataType );
	Load_int( false );
}

void Load_Operand( bool atStreamStart )
{
	Load_Stream( atStreamStart, varOperand, sizeof( Operand ) );
	varoperandDataType = &varOperand->dataType;
	Load_operandDataType( false );
	varoperandInternalDataUnion = &varOperand->internals;
	Load_operandInternalDataUnion( false );
}

void Load_Operator( bool atStreamStart )
{
	Load_Stream( atStreamStart, varOperator, sizeof( operationEnum ) );
	varint = reinterpret_cast< int * >( varOperator );
	Load_int( false );
}

void Load_entryInternalData( bool atStreamStart )
{
	if ( varexpressionEntry->type == 0 )
	{
		varOperator = reinterpret_cast< operationEnum * >( &varentryInternalData->op );
		Load_Operator( atStreamStart );
	}
	else
	{
		varOperand = &varentryInternalData->operand;
		Load_Operand( atStreamStart );
	}
}

void Load_expressionEntryType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varexpressionEntryType, sizeof( int ) );
	varint = reinterpret_cast< int * >( varexpressionEntryType );
	Load_int( false );
}

void Load_expressionEntry( bool atStreamStart )
{
	Load_Stream( atStreamStart, varexpressionEntry, sizeof( expressionEntry ) );
	varexpressionEntryType = &varexpressionEntry->type;
	Load_expressionEntryType( false );
	varentryInternalData = &varexpressionEntry->data;
	Load_entryInternalData( false );
}

expressionEntry * AllocLoad_expressionEntry()
{
	return reinterpret_cast< expressionEntry * >( DB_AllocStreamPos( 3 ) );
}

void Load_expressionEntry_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varexpressionEntry_ptr, sizeof( expressionEntry * ) );
	if ( *varexpressionEntry_ptr )
	{
		if ( DB_IsFollowingPtr( *varexpressionEntry_ptr ) )
		{
			*varexpressionEntry_ptr = AllocLoad_expressionEntry();
			DB_RegisterPointerTarget( *varexpressionEntry_ptr, "expressionEntry" );
			varexpressionEntry = *varexpressionEntry_ptr;
			Load_expressionEntry( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varexpressionEntry_ptr, "expressionEntry" );
		}
	}
}

void Load_expressionEntry_ptrArray( bool atStreamStart, int count )
{
	expressionEntry * *var;
	int i;
	Load_StreamArray( atStreamStart, varexpressionEntry_ptr, count, sizeof( expressionEntry * ) );
	var = varexpressionEntry_ptr;
	for ( i = 0; i < count; ++i )
	{
		varexpressionEntry_ptr = var;
		Load_expressionEntry_ptr( false );
		++var;
	}
}

expressionEntry * * AllocLoad_expressionEntry_ptr()
{
	return reinterpret_cast< expressionEntry * * >( DB_AllocStreamPos( 3 ) );
}

void Load_statement( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varstatement, sizeof( statement ) );
	varint = &varstatement->numEntries;
	Load_int( false );
	if ( varstatement->entries )
	{
		if ( DB_IsFollowingPtr( varstatement->entries ) )
		{
			varstatement->entries = AllocLoad_expressionEntry_ptr();
			DB_RegisterPointerTarget( varstatement->entries, "expressionEntry_ptr" );
			varexpressionEntry_ptr = varstatement->entries;
			Load_expressionEntry_ptrArray( true, varstatement->numEntries );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varstatement->entries, "expressionEntry_ptr", varstatement->numEntries );
		}
	}
	else if ( varstatement->numEntries )
	{
		DB_Fail( "statement->entries is missing" );
	}
}

Operand * AllocLoad_Operand()
{
	return reinterpret_cast< Operand * >( DB_AllocStreamPos( 3 ) );
}

statement * AllocLoad_statement()
{
	return reinterpret_cast< statement * >( DB_AllocStreamPos( 3 ) );
}

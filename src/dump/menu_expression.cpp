/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "menu_expression.h"
#include "asset_fields.h"
#include "menu_text.h"

#include <iterator>
#include <vector>

/*
The linker stores the parts of an expression one after the other, but not all of them: a "(" directly behind a function or a "!" is
missing, and so is the ")" that ends the expression.
*/

namespace
{
	// The linker ignores the case of the functions. This is the way in which the menus of the games write most of them
	constexpr const char *OPERATOR_TEXTS[] =
	{
		"", ")", "*", "/", "%", "+", "-", "!", "<", "<=", ">", ">=", "==", "!=", "&&", "||", "(", ",", "&", "|", "~", "<<", ">>",
		"sin", "cos", "min", "max", "milliseconds", "dvarInt", "dvarBool", "dvarFloat", "dvarString", "stat", "ui_active", "flashbanged", "scoped",
		"scoreboard_visible", "inKillcam", "player", "selecting_location", "team", "otherTeam", "marinesField", "opforField", "menuIsOpen",
		"writingData", "inLobby", "inPrivateParty", "privatePartyHost", "privatePartyHostInLobby", "aloneInParty", "adsJavelin", "weapLockBlink",
		"weapAttackTop", "weapAttackDirect", "secondsAsTime", "tableLookup", "locString", "localVarInt", "localVarBool", "localVarFloat",
		"localVarString", "timeLeft", "secondsAsCountdown", "gameMsgWndActive", "int", "string", "float", "gameTypeName", "gameType",
		"gameTypeDescription", "scoreAtRank", "friendsOnline", "spectatingClient", "statRangeAnyBitsSet", "keyBinding", "actionSlotUsable",
		"hudFade", "maxRecommendedPlayers", "acceptingInvite",
#ifdef GAME_COD5
		"gameHost", "isSplitscreen", "isSplitscreenHost", "splitscreenNum", "isCinematicFinished", "isSquadLeader", "getSquadId", "isArtillery",
		"getPlayerSquadId", "hasFriends", "hasPendingFriends", "hasInvites", "squadInviteSent", "isIntermission", "partyIsMissingMapPack",
		"partyMissingMapPackError", "anyNewMapPacks",
#else
		"isIntermission",
#endif
	};
	static_assert( std::size( OPERATOR_TEXTS ) == NUM_OPERATORS );

	struct Part
	{
		int op;						// OP_NOOP for a number or a text
		std::string text;
		int hiddenParentheses;		// how many "(" follow that the linker does not store
	};

	bool IsFunction( int op )
	{
		return op >= OP_FIRSTFUNCTIONCALL;
	}

	bool IsSign( int op )
	{
		switch ( op )
		{
		case OP_NOOP:
		case OP_LEFTPAREN:
		case OP_RIGHTPAREN:
		case OP_COMMA:
			return false;
		default:
			return !IsFunction( op );
		}
	}

	// True for a sign with a value on both sides
	bool IsCalculation( int op )
	{
		return IsSign( op ) && op != OP_NOT && op != OP_BITWISENOT;
	}

	std::string OperandText( const Operand &operand )
	{
		switch ( operand.dataType )
		{
		case VAL_INT:
			return std::to_string( operand.internals.intVal );
		case VAL_FLOAT:
			return MenuNumber( operand.internals.floatVal );
		case VAL_STRING:
			return MenuString( TextOrEmpty( operand.internals.string ) );
		default:
			return "0";
		}
	}

	std::vector< Part > StoredParts( const statement_s &expression )
	{
		constexpr int MAX_PARTS = 200;		// the linker refuses more

		std::vector< Part > parts;
		for ( const expressionEntry *entry : Elements( expression.entries, std::min( expression.numEntries, MAX_PARTS ) ) )
		{
			if ( !entry )
				continue;
			if ( entry->type == EET_OPERAND )
				parts.push_back( { OP_NOOP, OperandText( entry->data.operand ), 0 } );
			else if ( const int op = entry->data.op; op > OP_NOOP && op < NUM_OPERATORS )
				parts.push_back( { op, OPERATOR_TEXTS[op], IsFunction( op ) ? 1 : 0 } );
		}
		return parts;
	}

	// How the depth of the parentheses changes at a part
	int DepthChange( const Part &part )
	{
		return part.op == OP_LEFTPAREN ? 1 : part.op == OP_RIGHTPAREN ? -1 : part.hiddenParentheses;
	}

	// The first stored ")" at which the linker would end the expression. It does so when the depth is zero again
	std::ptrdiff_t FindEarlyEnd( const std::vector< Part > &parts )
	{
		int depth = 0;
		for ( size_t i = 0; i < parts.size(); ++i )
		{
			depth += DepthChange( parts[i] );
			if ( parts[i].op == OP_RIGHTPAREN && depth <= 0 )
				return i;
		}
		return -1;
	}

	// True when the first "(" behind a function can be the start of a calculation and not only of the arguments: "int( ( a + b ) / 2 )"
	bool StartsWithCalculation( const std::vector< Part > &parts, size_t function )
	{
		bool hasCalculation = false;
		int depth = 0;
		for ( size_t i = function + 1; i < parts.size(); ++i )
		{
			if ( depth == 0 && parts[i].op == OP_RIGHTPAREN )
				return hasCalculation;
			if ( depth == 0 && parts[i].op == OP_COMMA )
				return false;
			if ( depth == 0 && IsCalculation( parts[i].op ) )
				hasCalculation = true;
			depth += DepthChange( parts[i] );
		}
		return false;
	}

	// Adds the "(" that is missing in front of an early end: the nearest place where it makes sense, or else the nearest possible one
	bool AddParenthesis( std::vector< Part > &parts, std::ptrdiff_t end )
	{
		Part *nearest = nullptr;
		for ( std::ptrdiff_t i = end - 1; i >= 0; --i )
		{
			Part &part = parts[i];
			if ( part.op != OP_NOT && !IsFunction( part.op ) )
				continue;
			if ( part.op == OP_NOT ? part.hiddenParentheses == 0 : part.hiddenParentheses == 1 && StartsWithCalculation( parts, i ) )
			{
				++part.hiddenParentheses;
				return true;
			}
			if ( !nearest )
				nearest = &part;
		}
		if ( nearest )
			++nearest->hiddenParentheses;
		return nearest != nullptr;
	}

	/*
	Puts the parts together: "!( team( "name" ) == "TEAM_AXIS" && -1 < 2 )"
	*/
	class ExpressionText
	{
	public:
		void Add( int op, std::string_view text )
		{
			const bool isEmptyList = m_last == OP_LEFTPAREN && op == OP_RIGHTPAREN;
			// two signs without a space could be read as another one
			const bool isValueOfSign = m_isBehindSign && !IsSign( op );
			if ( !m_text.empty() && op != OP_COMMA && !isEmptyList && !isValueOfSign && !IsFunction( m_last ) )
				m_text += ' ';
			m_text += text;

			const bool isBehindValue = m_last == OP_RIGHTPAREN || m_isBehindOperand;
			m_isBehindSign = IsSign( op ) && ( !IsCalculation( op ) || ( ( op == OP_ADD || op == OP_SUBTRACT ) && !isBehindValue ) );
			m_isBehindOperand = op == OP_NOOP;
			m_last = op;
		}

		const std::string &Text() const { return m_text; }

	private:
		std::string m_text;
		int m_last = OP_NOOP;
		bool m_isBehindOperand = false;
		bool m_isBehindSign = false;		// behind a sign that belongs to the value that follows
	};
}

std::string MenuExpression( const statement_s &expression )
{
	std::vector< Part > parts = StoredParts( expression );
	for ( std::ptrdiff_t end = FindEarlyEnd( parts ); end >= 0 && AddParenthesis( parts, end ); )
		end = FindEarlyEnd( parts );

	ExpressionText text;
	int depth = 0;
	for ( const Part &part : parts )
	{
		text.Add( part.op, part.text );
		for ( int i = 0; i < part.hiddenParentheses; ++i )
			text.Add( OP_LEFTPAREN, "(" );
		depth += DepthChange( part );
	}
	// when more are open, the original expression ended with its semicolon
	if ( depth == 1 )
		text.Add( OP_RIGHTPAREN, ")" );
	return text.Text();
}

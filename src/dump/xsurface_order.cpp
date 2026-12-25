/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "xsurface_order.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <span>

/*
What the linker does (XModelReadSurface): the first triangle stays where it is. After it the linker always takes the triangle that has the
most vertices in common with the triangles taken before; of several such triangles the one with the smallest sum of its three vertex
numbers; of several with the same sum the first. In the end the vertices are numbered in the order of their first use.

The fastfile holds only the result. A file with its triangles in the order of the fastfile passes the linker unchanged if no waiting
triangle ever has a smaller sum than the triangle whose turn it is. What has to be found are therefore vertex numbers, a permutation of
0 .. vertCount - 1, with

	number[a] + number[b] + number[c] <= number[d] + number[e] + number[f]

for every triangle abc and every later triangle def that has as many used vertices as abc when abc is taken. How many vertices are used does
not depend on the numbers, so these rules are known beforehand. The numbers of the original file obey all of them.
*/

namespace
{
	// The numbers of the lower vertices must not have a larger sum than those of the upper vertices. Vertices that both triangles have are left
	// out; an unused place refers to an extra vertex behind the last one, whose number is always 0.
	struct SumRule
	{
		int lower[3];
		int upper[3];
		float share;	// 1 / number of vertices
	};

	// Consecutive triangles that are connected by common vertices. The linker finishes such a part before it begins the next one.
	struct SurfacePart
	{
		int firstTri, endTri;
		int firstVert, endVert;

		int VertCount() const { return endVert - firstVert; }
	};

	// Returns false if the vertices are not numbered in the order of their first use or a finished part is continued later.
	bool SplitIntoParts( const uint16_t *triIndices, int triCount, int vertCount, std::vector< SurfacePart > &parts )
	{
		int nextVert = 0;
		for ( int tri = 0; tri < triCount; ++tri )
		{
			const uint16_t *indices = &triIndices[tri * 3];
			const bool isNewPart = std::min( { indices[0], indices[1], indices[2] } ) >= nextVert;
			if ( isNewPart )
				parts.push_back( { tri, tri, nextVert, nextVert } );

			SurfacePart &part = parts.back();
			for ( int corner = 0; corner < 3; ++corner )
			{
				if ( indices[corner] > nextVert || indices[corner] < part.firstVert )
					return false;
				if ( indices[corner] == nextVert )
					++nextVert;
			}
			part.endTri = tri + 1;
			part.endVert = nextVert;
		}
		return nextVert == vertCount;
	}

	/*
	Collects the rules of one part or of several consecutive parts that were joined.

	Most rules follow from others: when a step leaves triangles waiting, it is enough to compare with the one of them that is taken first, and with
	those that get another used vertex before that.
	*/
	class RuleBuilder
	{
	public:
		RuleBuilder( const uint16_t *triIndices, const SurfacePart &part )
			: m_triIndices( triIndices + part.firstTri * 3 ),
			  m_triCount( part.endTri - part.firstTri ),
			  m_firstVert( part.firstVert ),
			  m_vertCount( part.VertCount() )
		{
		}

		// Returns false if the linker cannot have written the triangles in this order.
		bool Build( std::vector< SumRule > &rules );

	private:
		// Ten times more than the largest surfaces of the game need. A damaged fastfile must not cost hours or all memory.
		static constexpr int64_t MAX_COMPARISONS = 200'000'000;
		static constexpr size_t MAX_RULES = 1'000'000;

		// The steps after which the first, second and third vertex of a triangle are used, in ascending order.
		struct History
		{
			int usedAfter[3];

			int UsedVerts( int step ) const { return ( usedAfter[0] < step ) + ( usedAfter[1] < step ) + ( usedAfter[2] < step ); }
		};

		void FindHistories();
		bool AddRulesOfStep( int step, int usedVerts );
		void AddRulesOfPart( int firstStep, int endStep );
		void AddRule( int lowerTri, int upperTri );

		const uint16_t *m_triIndices;
		const int m_triCount;
		const int m_firstVert;
		const int m_vertCount;

		std::vector< History > m_histories;
		std::vector< std::vector< int > > m_risingAfter;	// triangles that get another used vertex by a step
		std::vector< int > m_waiting[4];					// triangles by the number of used vertices, some of them out of date
		std::vector< int > m_risingEarlier;
		std::vector< bool > m_hasLower;
		std::vector< SumRule > *m_rules = nullptr;
		int64_t m_comparisons = 0;
	};

	void RuleBuilder::FindHistories()
	{
		std::vector< int > firstUse( m_vertCount, -1 );
		m_histories.resize( m_triCount );
		m_risingAfter.assign( m_triCount, {} );
		for ( int tri = 0; tri < m_triCount; ++tri )
		{
			History &history = m_histories[tri];
			for ( int corner = 0; corner < 3; ++corner )
			{
				int &step = firstUse[m_triIndices[tri * 3 + corner] - m_firstVert];
				if ( step < 0 )
					step = tri;
				history.usedAfter[corner] = step;
			}
			std::sort( history.usedAfter, history.usedAfter + 3 );
			for ( int corner = 0; corner < 3; ++corner )
			{
				const int step = history.usedAfter[corner];
				if ( step < tri && ( corner == 2 || history.usedAfter[corner + 1] != step ) )
					m_risingAfter[step].push_back( tri );
			}
		}
	}

	void RuleBuilder::AddRule( int lowerTri, int upperTri )
	{
		m_hasLower[upperTri] = true;

		SumRule rule;
		std::fill_n( rule.lower, 3, m_vertCount );
		std::fill_n( rule.upper, 3, m_vertCount );
		int upper[3];
		for ( int corner = 0; corner < 3; ++corner )
			upper[corner] = m_triIndices[upperTri * 3 + corner] - m_firstVert;

		int lowerCount = 0;
		int upperCount = 3;
		for ( int corner = 0; corner < 3; ++corner )
		{
			const int vert = m_triIndices[lowerTri * 3 + corner] - m_firstVert;
			int *shared = std::find( upper, upper + upperCount, vert );
			if ( shared != upper + upperCount )
				std::copy( shared + 1, upper + upperCount--, shared );
			else
				rule.lower[lowerCount++] = vert;
		}
		if ( lowerCount == 0 )
			return;
		std::copy_n( upper, upperCount, rule.upper );
		rule.share = 0.5f / lowerCount;
		m_rules->push_back( rule );
	}

	// Returns false if a triangle with more used vertices waits, because the linker would have taken it, or if the surface is too large.
	bool RuleBuilder::AddRulesOfStep( int step, int usedVerts )
	{
		const auto isOutdated = [&]( int count ) {
			return [&, count]( int tri ) { return tri < step || m_histories[tri].UsedVerts( step ) != count; };
		};
		for ( int count = usedVerts + 1; count < 4; ++count )
		{
			std::erase_if( m_waiting[count], isOutdated( count ) );
			if ( !m_waiting[count].empty() )
				return false;
		}
		std::vector< int > &waiting = m_waiting[usedVerts];
		m_comparisons += waiting.size();
		std::erase_if( waiting, [&]( int tri ) { return tri == step || isOutdated( usedVerts )( tri ); } );

		int nextTaken = m_triCount;
		for ( int tri : waiting )
		{
			if ( tri < nextTaken && m_histories[tri].UsedVerts( tri ) == usedVerts )
				nextTaken = tri;
		}
		if ( nextTaken < m_triCount )
			AddRule( step, nextTaken );

		m_risingEarlier.clear();
		for ( int tri : waiting )
		{
			if ( tri != nextTaken && ( nextTaken == m_triCount || m_histories[tri].UsedVerts( nextTaken ) != usedVerts ) )
				m_risingEarlier.push_back( tri );
		}
		std::sort( m_risingEarlier.begin(), m_risingEarlier.end() );
		size_t kept = 0;
		for ( int tri : m_risingEarlier )
		{
			m_comparisons += kept;
			const bool followsFromOther = std::any_of( m_risingEarlier.begin(), m_risingEarlier.begin() + kept, [&]( int other ) {
				return m_histories[tri].UsedVerts( other ) == m_histories[other].UsedVerts( other );
			} );
			if ( !followsFromOther )
			{
				m_risingEarlier[kept++] = tri;
				AddRule( step, tri );
			}
		}
		return m_comparisons <= MAX_COMPARISONS && m_rules->size() <= MAX_RULES;
	}

	// The first triangle of a part comes before all others of the part and before the first triangle of the next part.
	void RuleBuilder::AddRulesOfPart( int firstStep, int endStep )
	{
		for ( int tri = firstStep + 1; tri < endStep; ++tri )
		{
			if ( !m_hasLower[tri] )
				AddRule( firstStep, tri );
		}
		if ( endStep < m_triCount )
			AddRule( firstStep, endStep );
	}

	bool RuleBuilder::Build( std::vector< SumRule > &rules )
	{
		rules.clear();
		m_rules = &rules;
		m_hasLower.assign( m_triCount, false );
		FindHistories();

		int partStep = 0;
		for ( int step = 0; step < m_triCount; ++step )
		{
			const int usedVerts = m_histories[step].UsedVerts( step );
			if ( usedVerts == 0 )
			{
				if ( step > 0 )
					AddRulesOfPart( partStep, step );
				partStep = step;
			}
			else if ( !AddRulesOfStep( step, usedVerts ) )
				return false;

			for ( int tri : m_risingAfter[step] )
				m_waiting[m_histories[tri].UsedVerts( step + 1 )].push_back( tri );
		}
		AddRulesOfPart( partStep, m_triCount );
		return true;
	}

	// Where a search begins, how long it may take, and how its margin falls: every cycle is twice as long as the one before.
	struct SearchPlan
	{
		bool shuffle;
		int stepCount;
		float margin;
		int cycleSteps;
	};

	/*
	Searches numbers that obey the rules.

	Every rule has a strength with which it pushes its lower vertices down and its upper vertices up. A step puts the vertices in the order of
	number + push, which gives the new numbers, and then corrects the strengths, one rule after the other, until the pushed numbers obey the
	rules again. This is the Douglas-Rachford iteration between the permutations and the vectors that obey the rules. Unlike a search that
	exchanges single vertices it moves whole regions of the surface at the same time, and it does not stop at numbers that nearly fit.

	The rules are asked to hold with a margin, and the strengths fade a little from step to step. Both are varied in cycles: a large margin
	and lasting strengths sort out the large regions, a small margin and fading strengths let the numbers settle. The margin has to become
	almost zero, because regular grids have many triangles with equal sums.
	*/
	class NumberSearch
	{
	public:
		NumberSearch( const std::vector< SumRule > &rules, int vertCount );

		// Begins with the given numbers and replaces them; returns true if the new ones obey all rules. The number of rules and vertices that
		// were visited is taken from workLeft.
		bool Run( std::vector< int > &number, const SearchPlan &plan, int64_t &workLeft );

	private:
		void Reorder( const std::vector< int > &number );
		bool ObeysRules( const std::vector< int > &number ) const;
		void CorrectStrengths( float margin );

		const std::vector< SumRule > &m_rules;
		const int m_vertCount;
		std::vector< int > m_order;			// the vertices in the order of their numbers
		std::vector< float > m_strength;	// of every rule
		std::vector< float > m_push;		// sum of the strengths that act on a vertex
		std::vector< float > m_pushed;		// the number of a vertex with its push
	};

	NumberSearch::NumberSearch( const std::vector< SumRule > &rules, int vertCount )
		: m_rules( rules ), m_vertCount( vertCount ), m_order( vertCount ), m_strength( rules.size() ), m_push( vertCount ), m_pushed( vertCount + 1 )
	{
	}

	// Sorts the vertices by number + push. The order rarely changes much from step to step.
	void NumberSearch::Reorder( const std::vector< int > &number )
	{
		for ( int vert = 0; vert < m_vertCount; ++vert )
			m_pushed[vert] = number[vert] + m_push[vert];

		int movesLeft = m_vertCount * 4;
		for ( int i = 1; i < m_vertCount && movesLeft >= 0; ++i )
		{
			const int vert = m_order[i];
			int place = i;
			for ( ; place > 0 && m_pushed[m_order[place - 1]] > m_pushed[vert]; --place )
				m_order[place] = m_order[place - 1];
			m_order[place] = vert;
			movesLeft -= i - place;
		}
		if ( movesLeft < 0 )
		{
			std::sort( m_order.begin(), m_order.end(), [&]( int a, int b ) {
				return m_pushed[a] != m_pushed[b] ? m_pushed[a] < m_pushed[b] : a < b;
			} );
		}
	}

	bool NumberSearch::ObeysRules( const std::vector< int > &number ) const
	{
		return std::all_of( m_rules.begin(), m_rules.end(), [&]( const SumRule &rule ) {
			return number[rule.lower[0]] + number[rule.lower[1]] + number[rule.lower[2]]
				<= number[rule.upper[0]] + number[rule.upper[1]] + number[rule.upper[2]];
		} );
	}

	void NumberSearch::CorrectStrengths( float margin )
	{
		float *const pushed = m_pushed.data();
		for ( size_t i = 0; i < m_rules.size(); ++i )
		{
			const SumRule &rule = m_rules[i];
			const float gap = ( pushed[rule.upper[0]] + pushed[rule.upper[1]] + pushed[rule.upper[2]] )
				- ( pushed[rule.lower[0]] + pushed[rule.lower[1]] + pushed[rule.lower[2]] );
			const float strength = std::max( m_strength[i] + ( margin - gap ) * rule.share, 0.0f );
			const float change = strength - m_strength[i];
			if ( change == 0.0f )
				continue;
			m_strength[i] = strength;
			for ( int vert : rule.lower )
				pushed[vert] -= change;
			for ( int vert : rule.upper )
				pushed[vert] += change;
		}
	}

	bool NumberSearch::Run( std::vector< int > &number, const SearchPlan &plan, int64_t &workLeft )
	{
		constexpr float LAST_MARGIN = 0.01f;
		constexpr float FIRST_FADING = 0.0001f;
		constexpr float LAST_FADING = 0.03f;
		constexpr int SWEEPS = 5;
		int cycleSteps = plan.cycleSteps;
		int cycleStep = 0;

		number.resize( m_vertCount + 1 );
		number[m_vertCount] = 0;
		m_pushed[m_vertCount] = 0.0f;
		for ( int vert = 0; vert < m_vertCount; ++vert )
			m_order[number[vert]] = vert;
		std::fill( m_strength.begin(), m_strength.end(), 0.0f );
		std::fill( m_push.begin(), m_push.end(), 0.0f );

		std::vector< int > previous;
		std::vector< float > start( m_vertCount );
		for ( int step = 0; step < plan.stepCount && workLeft > 0; ++step )
		{
			workLeft -= m_rules.size() * SWEEPS + m_vertCount;
			Reorder( number );
			previous = number;
			for ( int i = 0; i < m_vertCount; ++i )
				number[m_order[i]] = i;
			if ( ObeysRules( number ) )
			{
				number.pop_back();
				return true;
			}

			const float progress = static_cast< float >( cycleStep ) / cycleSteps;
			const float margin = plan.margin * std::pow( LAST_MARGIN / plan.margin, progress );
			const float lasting = 1.0f - FIRST_FADING * std::pow( LAST_FADING / FIRST_FADING, progress );
			if ( ++cycleStep == cycleSteps )
			{
				cycleStep = 0;
				cycleSteps *= 2;
			}

			for ( float &strength : m_strength )
				strength *= lasting;
			for ( int vert = 0; vert < m_vertCount; ++vert )
			{
				start[vert] = number[vert] + lasting * ( number[vert] - previous[vert] );
				m_pushed[vert] = start[vert];
			}
			for ( int sweep = 0; sweep < SWEEPS; ++sweep )
				CorrectStrengths( margin );
			for ( int vert = 0; vert < m_vertCount; ++vert )
				m_push[vert] = m_push[vert] * lasting + ( m_pushed[vert] - start[vert] );
		}
		number.pop_back();
		return false;
	}

	// Small parts are solved at once from the order of the fastfile, large ones more often from a random order.
	constexpr SearchPlan SINGLE_PART_PLANS[] = { { false, 100, 1.5f, 500 }, { true, 500, 1.5f, 500 } };
	constexpr SearchPlan JOINED_PART_PLANS[] = { { true, 1500, 1.5f, 500 }, { false, 1500, 1.5f, 500 }, { true, 1000, 8.0f, 1000 } };

	class SurfaceNumbering
	{
	public:
		SurfaceNumbering( const uint16_t *triIndices, std::vector< SurfacePart > parts, int64_t workLimit, std::vector< uint16_t > &fileNumber )
			: m_triIndices( triIndices ), m_parts( std::move( parts ) ), m_fileNumber( fileNumber ), m_workLeft( workLimit )
		{
		}

		bool Find();

	private:
		bool NumberPart( const SurfacePart &part, std::span< const SearchPlan > plans );
		void JoinNeighbors( size_t &partIndex );

		const uint16_t *m_triIndices;
		std::vector< SurfacePart > m_parts;
		std::vector< uint16_t > &m_fileNumber;
		std::vector< SumRule > m_rules;		// of the part that is being numbered
		std::minstd_rand m_random;
		int64_t m_workLeft;
	};

	// Distributes the numbers of a part anew among its vertices so that they obey m_rules.
	bool SurfaceNumbering::NumberPart( const SurfacePart &part, std::span< const SearchPlan > plans )
	{
		NumberSearch search( m_rules, part.VertCount() );
		std::vector< int > number( part.VertCount() );
		for ( const SearchPlan &plan : plans )
		{
			std::iota( number.begin(), number.end(), 0 );
			if ( plan.shuffle )
			{
				for ( int i = part.VertCount() - 1; i > 0; --i )
					std::swap( number[i], number[m_random() % ( i + 1 )] );
			}
			if ( search.Run( number, plan, m_workLeft ) )
			{
				for ( int vert = 0; vert < part.VertCount(); ++vert )
					m_fileNumber[part.firstVert + vert] = static_cast< uint16_t >( part.firstVert + number[vert] );
				return true;
			}
		}
		return false;
	}

	/*
	Some parts have no solution with consecutive numbers: they need gaps, and the vertices of other parts have to fill them. The parts behind
	are the better choice, because the first triangle of a part must not have a larger sum than any triangle of a later part.
	*/
	void SurfaceNumbering::JoinNeighbors( size_t &partIndex )
	{
		const int wantedVerts = m_parts[partIndex].VertCount() * 4;
		size_t first = partIndex;
		size_t last = partIndex;
		while ( last + 1 < m_parts.size() && m_parts[last].endVert - m_parts[first].firstVert < wantedVerts )
			++last;
		while ( first > 0 && m_parts[last].endVert - m_parts[first].firstVert < wantedVerts )
			--first;

		m_parts[first].endTri = m_parts[last].endTri;
		m_parts[first].endVert = m_parts[last].endVert;
		m_parts.erase( m_parts.begin() + first + 1, m_parts.begin() + last + 1 );
		partIndex = first;
	}

	bool SurfaceNumbering::Find()
	{
		for ( size_t part = 0; part < m_parts.size(); ++part )
		{
			if ( !RuleBuilder( m_triIndices, m_parts[part] ).Build( m_rules ) )
				return false;
			if ( NumberPart( m_parts[part], SINGLE_PART_PLANS ) )
				continue;
			do
			{
				JoinNeighbors( part );
				if ( m_workLeft <= 0 || !RuleBuilder( m_triIndices, m_parts[part] ).Build( m_rules ) )
					return false;
			} while ( !NumberPart( m_parts[part], JOINED_PART_PLANS ) );
		}
		return true;
	}

	/*
	A damaged surface can be without a solution, and a damaged fastfile can have many of them. Both limits are about four times more than any
	surface of the games needs.
	*/
	int64_t GetWorkLimit( int triCount, int vertCount )
	{
		constexpr int64_t MAX_WORK = 1'000'000'000;	// 15 to 20 seconds
		constexpr int64_t MAX_WORK_PER_ELEMENT = 60'000;
		return std::min( MAX_WORK, MAX_WORK_PER_ELEMENT * ( triCount + vertCount ) );
	}
}

bool FindXSurfaceVertexNumbers( const uint16_t *triIndices, int triCount, int vertCount, std::vector< uint16_t > &fileNumber )
{
	fileNumber.resize( vertCount );
	std::iota( fileNumber.begin(), fileNumber.end(), static_cast< uint16_t >( 0 ) );

	std::vector< SurfacePart > parts;
	if ( !SplitIntoParts( triIndices, triCount, vertCount, parts ) )
		return false;
	return SurfaceNumbering( triIndices, std::move( parts ), GetWorkLimit( triCount, vertCount ), fileNumber ).Find();
}

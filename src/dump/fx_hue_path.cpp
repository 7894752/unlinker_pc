/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_hue_path.h"

#include <algorithm>
#include <cmath>

namespace fx_curve
{

namespace
{
	using Color = ColorPath::Value;

	struct HueLine						// a color that changes evenly
	{
		Color start;					// at time 0
		Color end;						// at time 1

		Color At( double time ) const;
		Color BrightestAt( double time ) const;
	};

	struct Stretch						// samples whose hues lie on one line
	{
		int first;
		int last;
		HueLine line;
	};

	class HueSearch
	{
	public:
		explicit HueSearch( const std::vector< const std::vector< ColorBytes > * > &products )
			: m_products( products ), m_sampleCount( static_cast< int >( products.front()->size() ) ) {}

		ColorPath FindPath() const;

	private:
		double Time( double sample ) const { return sample / ( m_sampleCount - 1 ); }
		void AddSample( int sample, LeastSquares &equations, std::vector< double > &sum ) const;
		bool FitLine( const LeastSquares &equations, const std::vector< double > &sum, HueLine &line ) const;
		bool Explains( const HueLine &line, int first, int last ) const;
		std::vector< Stretch > FindStretches( bool isForward ) const;

		const std::vector< const std::vector< ColorBytes > * > &m_products;
		int m_sampleCount;
	};

	Color HueLine::At( double time ) const
	{
		Color color;
		for ( size_t channel = 0; channel < color.size(); ++channel )
			color[channel] = start[channel] + ( end[channel] - start[channel] ) * time;
		return color;
	}

	Color HueLine::BrightestAt( double time ) const
	{
		Color color = At( time );
		const double largest = *std::max_element( color.begin(), color.end() );
		for ( double &component : color )
			component = largest > 0.0 ? std::max( component, 0.0 ) / largest : 1.0;
		return color;
	}

	/*
	A product has the hue of the line when the cross product of both colors is 0. The unknown numbers are the colors at the ends.
	Changes that the rounding to bytes could hide do not count: then the ends stay as equal as possible.
	*/
	void HueSearch::AddSample( int sample, LeastSquares &equations, std::vector< double > &sum ) const
	{
		constexpr double ROUNDING = 2.0 / 12.0 / ( 255.0 * 255.0 );
		const double end = Time( sample ), start = 1.0 - end;
		for ( const std::vector< ColorBytes > *products : m_products )
		{
			const ColorBytes &product = ( *products )[sample];
			for ( size_t channel = 0; channel < 3; ++channel )
			{
				const size_t next = ( channel + 1 ) % 3;
				const double a = product[channel] / 255.0, b = product[next] / 255.0;
				equations.AddError( { { next, a * start }, { channel, -b * start }, { 3 + next, a * end }, { 3 + channel, -b * end } }, 0.0 );
				equations.AddError( { { channel, -1.0 }, { 3 + channel, 1.0 } }, 0.0, ROUNDING );
				sum[channel] += a;
				sum[3 + channel] += a;
			}
		}
	}

	bool HueSearch::FitLine( const LeastSquares &equations, const std::vector< double > &sum, HueLine &line ) const
	{
		const double largest = *std::max_element( sum.begin(), sum.end() );
		if ( largest == 0.0 )
		{
			line.start = line.end = { 1.0, 1.0, 1.0 };
			return true;
		}
		std::vector< double > ends = sum;
		for ( double &component : ends )
			component /= largest;
		if ( !equations.FindFlattest( ends ) )
			return false;
		std::copy( ends.begin(), ends.begin() + 3, line.start.begin() );
		std::copy( ends.begin() + 3, ends.end(), line.end.begin() );
		return true;
	}

	/*
	Every sample may have its own alpha here.
	*/
	bool HueSearch::Explains( const HueLine &line, int first, int last ) const
	{
		constexpr double TOLERANCE = 1.3 * 0.5 / 255.0;		// a little more than the rounding to bytes
		for ( int sample = first; sample <= last; ++sample )
		{
			const Color color = line.At( Time( sample ) );
			const double square = color[0] * color[0] + color[1] * color[1] + color[2] * color[2];
			for ( const std::vector< ColorBytes > *products : m_products )
			{
				const ColorBytes &product = ( *products )[sample];
				const double match = ( color[0] * product[0] + color[1] * product[1] + color[2] * product[2] ) / 255.0;
				const double alpha = square > 0.0 ? match / square : 0.0;
				if ( alpha < 0.0 )
					return false;
				for ( size_t channel = 0; channel < color.size(); ++channel )
				{
					if ( std::fabs( alpha * color[channel] - product[channel] / 255.0 ) > TOLERANCE )
						return false;
				}
			}
		}
		return true;
	}

	/*
	Makes every stretch as long as possible, starting at one end of the curve.
	*/
	std::vector< Stretch > HueSearch::FindStretches( bool isForward ) const
	{
		constexpr size_t UNKNOWNS = 6;
		std::vector< Stretch > stretches;
		for ( int done = 0; done < m_sampleCount; )
		{
			LeastSquares equations( UNKNOWNS );
			std::vector< double > sum( UNKNOWNS, 0.0 );
			Stretch longest = {};
			int count = 0;
			for ( ; done + count < m_sampleCount; ++count )
			{
				Stretch stretch = { done, done + count, {} };
				if ( !isForward )
					stretch = { m_sampleCount - 1 - stretch.last, m_sampleCount - 1 - stretch.first, {} };
				AddSample( isForward ? stretch.last : stretch.first, equations, sum );
				if ( !FitLine( equations, sum, stretch.line ) || ( count > 0 && !Explains( stretch.line, stretch.first, stretch.last ) ) )
					break;
				longest = stretch;
			}
			stretches.push_back( longest );
			done += std::max( count, 1 );
		}
		if ( !isForward )
			std::reverse( stretches.begin(), stretches.end() );
		return stretches;
	}

	static double Difference( const Color &a, const Color &b )
	{
		double largest = 0.0;
		for ( size_t channel = 0; channel < a.size(); ++channel )
			largest = std::max( largest, std::fabs( a[channel] - b[channel] ) );
		return largest;
	}

	/*
	From the start of the curve every stretch reaches as far as possible, and so it does from the end. Between both limits there is
	one key where the hues of both lines meet, or a key on each line when the hue jumps.
	*/
	ColorPath HueSearch::FindPath() const
	{
		constexpr double SMALLEST_DISTANCE = 0.002;
		constexpr double SAME_HUE = 0.02;
		constexpr int STEPS = 8;
		const std::vector< Stretch > before = FindStretches( true );
		std::vector< Stretch > behind = FindStretches( false );
		if ( behind.size() != before.size() )
			behind = before;

		ColorPath path;
		const auto addKey = [&]( double time, const Color &color )
		{
			if ( !path.times.empty() && ( time < path.times.back() + SMALLEST_DISTANCE || time > 1.0 - SMALLEST_DISTANCE ) )
				return;
			path.times.push_back( time );
			path.values.push_back( color );
		};
		addKey( 0.0, before.front().line.BrightestAt( 0.0 ) );
		for ( size_t i = 1; i < before.size(); ++i )
		{
			const HueLine &left = before[i - 1].line, &right = behind[i].line;
			const double middle = ( before[i - 1].last + behind[i].first ) * 0.5;
			const double reach = std::fabs( before[i - 1].last - behind[i].first ) * 0.5;
			double meeting = Time( middle );
			double difference = Difference( left.BrightestAt( meeting ), right.BrightestAt( meeting ) );
			for ( int step = -STEPS; step <= STEPS; ++step )
			{
				const double time = Time( middle + reach * step / STEPS );
				const double here = Difference( left.BrightestAt( time ), right.BrightestAt( time ) );
				if ( here < difference )
				{
					difference = here;
					meeting = time;
				}
			}
			if ( difference <= SAME_HUE )
			{
				addKey( meeting, left.BrightestAt( meeting ) );
				continue;
			}
			const double jump = Time( before[i - 1].last + 0.25 ), landing = Time( before[i - 1].last + 0.75 );
			addKey( jump, left.BrightestAt( jump ) );
			addKey( landing, before[i].line.BrightestAt( landing ) );
		}
		path.times.push_back( 1.0 );
		path.values.push_back( before.back().line.BrightestAt( 1.0 ) );
		return path;
	}
}

ColorPath FindHuePath( const std::vector< const std::vector< ColorBytes > * > &products )
{
	return HueSearch( products ).FindPath();
}

}

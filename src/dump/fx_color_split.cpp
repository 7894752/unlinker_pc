/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_color_split.h"
#include "dump/fx_hue_path.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace fx_curve
{

static size_t NumberCount( const std::vector< CurveFit > &fits )
{
	size_t count = 0;
	for ( const CurveFit &fit : fits )
		count += NumberCount( fit.curve );
	return count;
}

namespace
{
	class ProductSplitter
	{
	public:
		explicit ProductSplitter( const std::vector< StoredProducts > &products ) { m_model.products = products; }

		std::vector< ProductSplit > FindSplits();

	private:
		std::vector< ColorPath > FindHues() const;
		std::vector< std::vector< ColorPath > > ListStarts() const;
		void SplitFrom( const std::vector< ColorPath > &colors );
		bool FreeAlphas();
		bool FitAlphas();
		bool RemoveKey();
		void RoundColors();
		void BrightenAlphas();
		void KeepSplit();

		size_t CountOf( size_t StoredProducts::*index ) const;
		double BestAlpha( size_t alpha, int sample ) const;
		Interval AlphaRange( size_t alpha, int sample ) const;

		ProductModel m_model;
		ProductSplit m_split;			// the model as it is written
		std::vector< ProductSplit > m_found;
		size_t m_fewestNumbers = SIZE_MAX;
	};

	/*
	The alpha that comes closest to the products of a sample with the present colors.
	*/
	double ProductSplitter::BestAlpha( size_t alpha, int sample ) const
	{
		double match = 0.0, square = 0.0;
		for ( const StoredProducts &products : m_model.products )
		{
			if ( products.alpha != alpha )
				continue;
			const ColorPath::Value color = m_model.colors[products.color].At( m_model.Time( sample ) );
			for ( size_t channel = 0; channel < color.size(); ++channel )
			{
				match += color[channel] * products.samples[sample][channel] / 255.0;
				square += color[channel] * color[channel];
			}
		}
		return square > 0.0 ? std::clamp( match / square, 0.0, 1.0 ) : 0.0;
	}

	size_t ProductSplitter::CountOf( size_t StoredProducts::*index ) const
	{
		size_t count = 0;
		for ( const StoredProducts &products : m_model.products )
			count = std::max( count, products.*index + 1 );
		return count;
	}

	/*
	The hue of a product does not depend on alpha, so it gives the keys of the colors.
	*/
	std::vector< ColorPath > ProductSplitter::FindHues() const
	{
		std::vector< ColorPath > colors;
		for ( size_t color = 0; color < CountOf( &StoredProducts::color ); ++color )
		{
			std::vector< const std::vector< ColorBytes > * > samples;
			for ( const StoredProducts &products : m_model.products )
			{
				if ( products.color == color )
					samples.push_back( &products.samples );
			}
			colors.push_back( FindHuePath( samples ) );
		}
		return colors;
	}

	/*
	In the beginning alpha has a key at every sample, so that only the colors can be wrong.
	*/
	bool ProductSplitter::FreeAlphas()
	{
		m_model.alphas.clear();
		for ( size_t alpha = 0; alpha < CountOf( &StoredProducts::alpha ); ++alpha )
		{
			AlphaPath path;
			path.areTimesFixed = true;
			for ( int sample = 0; sample < m_model.SampleCount(); ++sample )
			{
				path.times.push_back( m_model.Time( sample ) );
				path.values.push_back( { BestAlpha( alpha, sample ) } );
			}
			m_model.alphas.push_back( std::move( path ) );
		}
		m_model.Improve( 20 );
		return m_model.Satisfy();
	}

	/*
	All values of alpha that give the stored products of a sample, with the colors as they are written.
	*/
	Interval ProductSplitter::AlphaRange( size_t alpha, int sample ) const
	{
		const Interval nothing = { 1.0, 0.0 };
		Interval range = { 0.0, 1.0 };
		for ( const StoredProducts &products : m_model.products )
		{
			if ( products.alpha != alpha )
				continue;
			float color[MAX_DIMENSIONS];
			Evaluate( m_split.colors[products.color], SampleTime( sample, m_model.SampleCount() - 1 ), color );
			for ( size_t channel = 0; channel < 3; ++channel )
			{
				const ValueRange product = ColorRange( products.samples[sample][channel] );
				if ( color[channel] > 0.0f )
					range = Intersect( range, { static_cast< double >( product.low ) / color[channel], static_cast< double >( product.high ) / color[channel] } );
				else if ( product.low > 0.0f )
					return nothing;
			}
		}
		return range;
	}

	/*
	Writes the colors of the model and looks for the alpha curves with the fewest keys that belong to them.
	*/
	bool ProductSplitter::FitAlphas()
	{
		m_split = {};
		for ( const ColorPath &path : m_model.colors )
		{
			Curve &curve = m_split.colors.emplace_back();
			curve.dimensions = 3;
			for ( size_t key = 0; key < path.times.size(); ++key )
			{
				Key &written = curve.keys.emplace_back();
				written.time = EditorNumber( path.times[key] );
				for ( size_t channel = 0; channel < 3; ++channel )
					written.value[channel] = EditorNumber( path.values[key][channel] );
			}
			if ( curve.keys.size() == 1 )
			{
				curve.keys.push_back( curve.keys.front() );
				curve.keys.back().time = 1.0f;
			}
		}

		for ( size_t alpha = 0; alpha < m_model.alphas.size(); ++alpha )
		{
			CurveFit &fit = m_split.alphas.emplace_back();
			fit.samples.window = &EditorWindow::Alpha();
			for ( int sample = 0; sample < m_model.SampleCount(); ++sample )
			{
				// a little narrower than necessary because the linker rounds the product
				constexpr double MARGIN = 5e-4;
				const Interval range = AlphaRange( alpha, sample );
				if ( range.IsEmpty() )
					return false;
				const Interval inside = range.Part( MARGIN, 1.0 - MARGIN );
				const double low = range.low > 0.0 ? inside.low : 0.0, high = range.high < 1.0 ? inside.high : 1.0;
				fit.samples.ranges.push_back( { ValueRange{ static_cast< float >( low ), static_cast< float >( high ) } } );
			}
			if ( !FitCurve( fit ) )
				return false;

			AlphaPath path;
			for ( const Key &key : fit.curve.keys )
			{
				path.times.push_back( key.time );
				path.values.push_back( { key.value[0] } );
			}
			m_model.alphas[alpha] = std::move( path );
		}
		return true;
	}

	/*
	Every key that can go: those between the ends, or the end of a curve with two keys, which becomes constant.
	*/
	template< size_t DIMENSIONS >
	static size_t RemovableKeyCount( const KeyPath< DIMENSIONS > &path )
	{
		return path.times.size() == 2 && !path.isEndFixed ? 1 : path.InnerKeyCount();
	}

	template< size_t DIMENSIONS >
	static void RemoveKeyOf( KeyPath< DIMENSIONS > &path, size_t key )
	{
		if ( path.times.size() == 2 )
		{
			for ( size_t i = 0; i < DIMENSIONS; ++i )
				path.values[0][i] = ( path.values[0][i] + path.values[1][i] ) * 0.5;
		}
		path.times.erase( path.times.begin() + key );
		path.values.erase( path.values.begin() + key );
	}

	/*
	Takes the key away whose absence the other ones can balance best. False when every key is necessary.
	*/
	bool ProductSplitter::RemoveKey()
	{
		constexpr double COLOR_KEYS_FIRST = 0.7;		// they have more numbers than alpha keys
		constexpr size_t MAX_IMPROVED = 12;
		constexpr size_t MAX_TRIES = 3;
		constexpr double HOPELESS = 3.0;
		struct Choice
		{
			ProductModel model;
			double weight;
			double error;
		};
		std::vector< Choice > choices;
		const auto keepBest = [&]( size_t count )
		{
			for ( Choice &choice : choices )
				choice.error = choice.model.SquaredError() * choice.weight;
			std::stable_sort( choices.begin(), choices.end(), []( const Choice &a, const Choice &b ) { return a.error < b.error; } );
			if ( choices.size() > count )
				choices.resize( count );
		};
		const auto addChoices = [&]( auto ProductModel::*paths, double weight )
		{
			for ( size_t path = 0; path < ( m_model.*paths ).size(); ++path )
			{
				for ( size_t key = 1; key <= RemovableKeyCount( ( m_model.*paths )[path] ); ++key )
				{
					choices.push_back( { m_model, weight, 0.0 } );
					RemoveKeyOf( ( choices.back().model.*paths )[path], key );
				}
			}
		};
		addChoices( &ProductModel::colors, COLOR_KEYS_FIRST );
		addChoices( &ProductModel::alphas, 1.0 );
		keepBest( MAX_IMPROVED );
		for ( Choice &choice : choices )
			choice.model.Improve( 10 );
		keepBest( MAX_TRIES );
		for ( Choice &choice : choices )
		{
			if ( choice.model.LargestError() < HOPELESS && choice.model.Satisfy() )
			{
				m_model = std::move( choice.model );
				return true;
			}
		}
		return false;
	}

	/*
	Most colors of the editor are parts of 255. Takes them when the alphas can balance the difference.
	*/
	void ProductSplitter::RoundColors()
	{
		const EditorWindow &window = EditorWindow::Color();
		const auto round = []( const EditorNumbers &numbers, double distance, double &value )
		{
			if ( const float *number = numbers.FindNearest( { value - distance, value + distance } ) )
				value = *number;
		};
		for ( const bool areTimesRounded : { true, false } )
		{
			ProductModel rounded = m_model;
			for ( ColorPath &path : rounded.colors )
			{
				for ( ColorPath::Value &color : path.values )
				{
					for ( double &component : color )
						round( window.values, 0.5 / 255.0, component );
				}
				path.areValuesFixed = true;
				for ( size_t key = 1; areTimesRounded && key + 1 < path.times.size(); ++key )
					round( window.times, 0.002, path.times[key] );
				path.areTimesFixed = areTimesRounded;
			}
			if ( rounded.Satisfy() )
			{
				m_model = std::move( rounded );
				return;
			}
		}
	}

	/*
	Colors and alphas can share the brightness in many ways. This one gives as much as possible to the alphas.
	*/
	void ProductSplitter::BrightenAlphas()
	{
		double highest = 0.0;
		for ( const AlphaPath &path : m_model.alphas )
		{
			for ( const AlphaPath::Value &alpha : path.values )
				highest = std::max( highest, alpha[0] );
		}
		if ( highest == 0.0 )
			return;
		for ( AlphaPath &path : m_model.alphas )
		{
			for ( AlphaPath::Value &alpha : path.values )
				alpha[0] /= highest;
		}
		for ( ColorPath &path : m_model.colors )
		{
			for ( ColorPath::Value &color : path.values )
			{
				for ( double &component : color )
					component *= highest;
			}
		}
	}

	void ProductSplitter::KeepSplit()
	{
		const auto isSame = [&]( const ProductSplit &split ) { return split.HasSameCurves( m_split ); };
		if ( !FitAlphas() || std::any_of( m_found.begin(), m_found.end(), isSame ) )
			return;
		m_found.push_back( m_split );
		m_fewestNumbers = std::min( m_fewestNumbers, m_split.NumberCount() );
	}

	void ProductSplitter::SplitFrom( const std::vector< ColorPath > &colors )
	{
		constexpr size_t HOPELESS = 4;		// so many numbers more are seldom saved by removing keys
		m_model.colors = colors;
		if ( !FreeAlphas() || !FitAlphas() || ( !m_found.empty() && m_split.NumberCount() > m_fewestNumbers + HOPELESS ) )
			return;
		while ( RemoveKey() )
		{
		}
		const ProductModel exact = m_model;
		RoundColors();
		KeepSplit();
		m_model = exact;
		KeepSplit();
		m_model = exact;
		BrightenAlphas();
		RoundColors();
		KeepSplit();
	}

	/*
	Alpha can take over changes of the brightness. So a color can also go to black at the end, and one that changes evenly could be
	constant.
	*/
	std::vector< std::vector< ColorPath > > ProductSplitter::ListStarts() const
	{
		constexpr size_t MAX_KEYS = 10;
		const std::vector< ColorPath > colors = FindHues();
		std::vector< ColorPath > constant = colors, fading = colors;
		bool isSimple = true;
		for ( size_t color = 0; color < colors.size(); ++color )
		{
			if ( colors[color].times.size() > MAX_KEYS )
				return {};
			fading[color].values.back() = { 0.0, 0.0, 0.0 };
			fading[color].isEndFixed = true;
			if ( colors[color].times.size() == 2 )
				RemoveKeyOf( constant[color], 1 );
			else
				isSimple = false;
		}
		if ( isSimple )
			return { constant, colors, fading };
		return { colors, fading };
	}

	std::vector< ProductSplit > ProductSplitter::FindSplits()
	{
		for ( const std::vector< ColorPath > &start : ListStarts() )
			SplitFrom( start );
		std::stable_sort( m_found.begin(), m_found.end(), []( const ProductSplit &a, const ProductSplit &b ) { return a.NumberCount() < b.NumberCount(); } );
		return m_found;
	}
}

size_t ProductSplit::NumberCount() const
{
	size_t count = fx_curve::NumberCount( alphas );
	for ( const Curve &color : colors )
		count += fx_curve::NumberCount( color );
	return count;
}

bool ProductSplit::HasSameCurves( const ProductSplit &other ) const
{
	const auto isSame = []( const CurveFit &a, const CurveFit &b ) { return a.curve == b.curve; };
	return colors == other.colors && std::equal( alphas.begin(), alphas.end(), other.alphas.begin(), other.alphas.end(), isSame );
}

std::vector< ProductSplit > SplitProducts( const std::vector< StoredProducts > &products )
{
	return ProductSplitter( products ).FindSplits();
}

}

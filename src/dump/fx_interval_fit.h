/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_INTERVAL_FIT_H
#define DUMP_FX_INTERVAL_FIT_H

#include "dump/fx_curve_keys.h"

struct FxElemDef;

/*
The samples do not say where exactly a key was when the curve bends twice within two or three samples. The number of samples
does: the linker chose it from the places of all keys. This part moves such keys until the linker chooses the stored number.
*/
namespace fx_curve
{

// the most intervals that the linker allows for the life span of an element
int MaxIntervalCount( const FxElemDef &elem );

class IntervalFit
{
public:
	IntervalFit( int wantedCount, int maxCount );

	// a curve the linker looks at; its samples stay the same when its keys move
	void Add( CurveFit &fit );

	// a curve the linker looks at whose keys must stay
	void AddFixed( Curve &curve );

	// a curve the linker looks at although it is multiplied with 0: any keys with values of the same sign give the same samples
	void AddUnused( Curve &curve );

	// both change the curves until the linker takes the wanted number; they stay as they are when nothing helps
	bool MoveKeys();			// other places between the same samples
	bool ChangeLayouts();		// also other ways to divide the samples into runs

private:
	struct Choice
	{
		JointKeys keys;
		ErrorProfile profile;		// errors of these keys only
		int cost;
	};

	using Part = std::vector< Choice >;			// one joint; the first choice belongs to the solution without given keys

	struct Solution								// one way to divide the samples of a curve into runs
	{
		KeySearch search;
		Curve curve;
		std::vector< Part > parts;
		int cost;
	};

	struct AdjustableCurve
	{
		const CurveSamples *samples;
		RunLayout layout;
		Curve *target;
		ErrorProfile profile;
		std::vector< Solution > solutions;		// the present one first; none when the keys cannot move
	};

	struct PartSelection
	{
		size_t choice;
		bool isFixed;							// chosen to change the number of intervals
	};

	struct Alternative							// another way to divide the samples that was not tried yet
	{
		size_t curve;
		RunLayout layout;
		int rank;								// the lowest ones are the most probable
	};

	struct CurveSelection
	{
		size_t solution = 0;
		std::vector< PartSelection > parts;
	};

	using Selection = std::vector< CurveSelection >;

	struct Remedy								// other keys for one joint, perhaps with another way to divide the samples
	{
		size_t curve;
		CurveSelection selection;
		float missingError;
		int cost;
	};

	float MissingError( const ErrorProfile &errors ) const;

	Part ListPart( const Solution &solution, const JointKeys &present ) const;
	void AddSolution( AdjustableCurve &curve, const RunLayout &layout ) const;
	void AddPresentSolutions();
	std::vector< Alternative > ListAlternatives() const;

	float SmallestError( const Solution &solution ) const;
	bool SelectSmallErrors( const Solution &solution, float allowedError, CurveSelection &selection ) const;
	bool SelectSmallErrors( float allowedError, Selection &selection ) const;
	ErrorProfile Errors( size_t curve, const CurveSelection &selection ) const;
	ErrorProfile Errors( const Selection &selection ) const;
	void ListRemedies( size_t curve, const Selection &selection, float missingError, float allowedError, std::vector< Remedy > &remedies ) const;
	bool Resolve( const Selection &selection, float allowedError, int depth );
	std::vector< float > ListErrorLevels() const;
	bool Search();
	void Simplify( Selection &selection ) const;
	bool CalculateCurves( const Selection &selection, std::vector< Curve > &curves, ErrorProfile &errors ) const;
	bool Carry( const Selection &selection );
	bool CarryWithUnusedCurve();

	const int m_wantedCount;
	const int m_maxCount;
	std::vector< AdjustableCurve > m_curves;
	Curve *m_unused = nullptr;
	int m_remainingSteps = 0;
	int m_remainingAttempts = 0;
};

}

#endif

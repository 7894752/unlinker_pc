/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_CURVE_KEYS_H
#define DUMP_FX_CURVE_KEYS_H

#include "dump/fx_key_finder.h"

/*
Calculates the keys between the runs of a curve. Where the samples leave a choice, the smoothest curve with the shortest numbers
is taken.
*/
namespace fx_curve
{

/*
The keys of one joint. Joint i lies before run i, the last one behind the last run.
*/
struct JointKeys
{
	size_t joint;
	std::vector< Key > keys;
};

class KeySearch
{
public:
	KeySearch( const CurveSamples &samples, const RunLayout &layout ) : m_finder( samples, layout ), m_joints( layout ) {}

	// a joint that no pair of floats can produce gets another key; false when nothing gives the samples
	bool Solve( Curve &curve );

	// the same with given keys for some joints, after a successful Solve
	bool SolveWith( const std::vector< JointKeys > &given, Curve &curve ) const;

	// takes the solved curve apart; every joint without keys is left out
	std::vector< JointKeys > SplitCurve( const Curve &curve ) const;

	const KeyFinder &Finder() const { return m_finder; }

private:
	struct Slot
	{
		size_t joint;
		Candidates candidates;
	};

	struct State					// the cheapest way to a candidate
	{
		Key key;
		int cost;
		int previous;				// index of the state before
	};

	using States = std::vector< State >;

	void FillSlots();
	void FillWithTimes( size_t joint );
	void FillJoint( size_t joint );
	void FillBridge( size_t joint );
	void FillLoneSample( size_t joint );
	void FillLoneKey( size_t joint );
	void FillWithChoices( size_t joint );
	void FillEnd( size_t joint );
	bool AddKeyToJoint( size_t failedSlot );

	int CostOfChange( const Key &from, const Key &to ) const;
	void AddState( const Candidate &candidate, const States &previous, States &states ) const;
	bool ChooseRoughKeys( const std::vector< const Slot * > &slots, Curve &curve ) const;
	bool ChooseKeys( const std::vector< const Slot * > &slots, Curve &curve, size_t &failedSlot ) const;

	KeyFinder m_finder;
	RunLayout m_joints;			// with the additional keys
	std::vector< Slot > m_slots;
};

/*
Keys at the samples only, for samples that no small number of lines explains. The curve only changes when they give all samples.
*/
bool KeysAtSamples( const CurveSamples &samples, Curve &curve );

/*
A curve together with what is needed to move its keys later.
*/
struct CurveFit
{
	CurveSamples samples;		// as values of the curve, without the scale of its graph
	RunLayout layout;			// empty when only keys at the samples help
	Curve curve;
};

/*
Finds the runs and the keys for the samples of a fit. Without a solution the fit stays as it is.
*/
bool FitCurve( CurveFit &fit );

}

#endif

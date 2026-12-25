/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_JOINT_CHOICES_H
#define DUMP_FX_JOINT_CHOICES_H

#include "dump/fx_key_finder.h"

/*
Where a curve bends twice within two or three samples, many places of the keys give the same samples. This part lists some of
them, spread over the whole gap between the runs.
*/
namespace fx_curve
{

class JointChoices
{
public:
	using Keys = std::vector< Key >;

	JointChoices( const KeyFinder &finder, size_t joint ) : m_finder( finder ), m_joint( joint ), m_gap( finder.Gap( joint ) ) {}

	// only keys that give all samples together with the keys before and behind the joint, when these are known
	std::vector< Keys > List( Joint kind, const Key *previous, const Key *next );

private:
	const Candidate *FindFitting( const Candidates &candidates, const Key *previous, const Key *next ) const;

	void ListSingleKeys();
	void ListMeetings();
	void ListBridges();
	void ListLoneSamples();
	void ListLoneKeys();
	void ListLonePairs();
	void ListPairsAtEnd();
	void ListRoughKeys( Joint kind );

	const KeyFinder &m_finder;
	const size_t m_joint;
	const Interval m_gap;
	const Key *m_previous = nullptr;
	const Key *m_next = nullptr;
	std::vector< Keys > m_choices;
};

}

#endif

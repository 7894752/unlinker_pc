/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_STATES_H
#define MATERIAL_STATES_H

#include "state_solver.h"

#include <map>
#include <memory>

/*
A fastfile has the render state of every pass of every material. The raw files have a reference state for each material and a state map for
each pass of a technique instead. This class finds both: the state maps from the names of the techniques, the reference states from the state
maps. A technique with another state map than its name tells shows itself by materials without a solution; its state map then follows from the
render states of all materials that use it.
*/
class MaterialStates
{
public:
	// the number of a pass, a new one for a new technique
	int NumberOfPass( std::string_view technique, unsigned int pass );
	// the same for a technique that is not in the fastfile, only the name of its technique set is known
	int NumberOfUnknownPass( std::string_view techSet, bool forModel, int techniqueType );

	struct RenderState
	{
		int pass;
		StateBits bits;

		bool operator==( const RenderState &other ) const = default;
	};

	// returns the number of the material; for forModel and isDecal see SolveReferenceState()
	int AddMaterial( const std::vector< RenderState > &renderStates, bool forModel, bool isDecal );

	void Solve();

	const StateMap &StateMapOfPass( int pass ) const { return *m_passes[pass].map; }
	const ReferenceState &ReferenceOfMaterial( int material ) const { return m_materials[material].reference; }
	// false when no reference state gives all render states of the material
	bool IsSolved( int material ) const { return m_materials[material].isSolved; }

private:
	struct Pass
	{
		const StateMap *map;
		std::string name;		// for a new state map; empty when the fastfile does not contain the technique
	};

	struct MaterialState
	{
		std::vector< RenderState > renderStates;
		bool forModel;
		bool isDecal;
		ReferenceState reference;
		bool isSolved;
	};

	bool SolveMaterial( MaterialState &material, const std::vector< RenderState > &renderStates ) const;
	std::vector< RenderState > SolveWithoutDoubtful( MaterialState &material, const std::vector< bool > &isTrusted ) const;
	std::map< int, std::vector< StateSample > > SamplesOfDoubtfulPasses();
	void FindStateMap( Pass &pass, const std::vector< StateSample > &samples );
	bool FindOtherStateMaps();

	std::vector< Pass > m_passes;
	std::map< std::string, int > m_passNumbers;
	std::vector< MaterialState > m_materials;
	std::vector< std::unique_ptr< StateMap > > m_newStateMaps;
};

#endif

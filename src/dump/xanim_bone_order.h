/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XANIM_BONE_ORDER_H
#define XANIM_BONE_ORDER_H

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

struct XAnimParts;
struct XModel;
class DumpContext;

/*
The exporter sorted the bones of an animation by their depth in the skeleton and those of the same depth by name. The linker sorts them
again, by the kind of their keys, and forgets the old order. What is left of it are five sorted lists of bones for every animation: when a
name comes before the name of the bone in front of it, the bone must lie deeper. Together with the bones of the models and the lists of all the
other animations with the same skeleton this is enough to put them in order again.

The string table of the fastfile knows more. It is sorted by the places of the strings in the memory of the linker, and a string that came
later has a higher place. So the names that an animation brought in stand there in the order of its file.
*/
class XAnimBoneOrder
{
public:
	// looks at all models and animations of the fastfile
	explicit XAnimBoneOrder( const DumpContext &context );

	// the bones of the animation in the order of its file, as indexes of XAnimParts::names
	std::vector< int > Find( const XAnimParts &anim );

	struct ListedBone
	{
		uint16_t name;
		int depth;		// how much deeper than the first bone of the list it is at least

		bool operator==( const ListedBone & ) const = default;
	};

	// What a model or an animation tells about its skeleton
	struct Source
	{
		std::vector< uint16_t > names;
		std::vector< std::vector< ListedBone > > lists;
		std::vector< std::pair< uint16_t, uint16_t > > parents;		// the names of a bone and its parent

		bool operator==( const Source & ) const = default;
	};

private:
	void FindFirstPlaces();
	void FindWeaponModels();
	void AddList( const uint16_t *names, int count, Source &source ) const;
	Source ReadModel( const XModel &model ) const;
	Source ReadAnimation( const XAnimParts &anim ) const;
	void AddNewNames( const XAnimParts &anim, Source &source ) const;
	bool CanBeLater( int string ) const;
	int AddSource( Source source );
	Source MakeRoot( const std::vector< uint16_t > &names, const char *root, int distance ) const;
	std::vector< int > FindLevels( const std::vector< uint16_t > &names, const std::set< int > &weaponSources ) const;

	const DumpContext &m_context;
	std::vector< int > m_firstPlaces;		// for every script string the place of the first model or animation that has it
	std::vector< Source > m_sources;
	std::map< std::string, std::set< int > > m_weaponSources;		// for every animation of a weapon the models that it moves
	std::map< std::pair< std::vector< uint16_t >, std::set< int > >, std::vector< int > > m_levels;		// for every set of names and models
};

#endif

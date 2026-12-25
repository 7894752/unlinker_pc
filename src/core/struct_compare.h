/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef STRUCT_COMPARE_H
#define STRUCT_COMPARE_H

#include "compare_report.h"
#include "struct_table.h"

#include <deque>
#include <unordered_map>
#include <utility>

// Walks through the same asset of two fastfiles at the same time, guided by the tables of struct_table.h.
class StructComparison
{
public:
	StructComparison( const LoadedZone &a, const LoadedZone &b, const CompareOptions &options, CompareReport &report );

	AssetComparison CompareAsset( XAssetType type, const std::string &name, XAssetHeader a, XAssetHeader b );

	// Call it after all assets: are the data in the same order in both files?
	void CompareDataOrder();

private:
	struct PathStep
	{
		const char *name;	// null for an element of an array
		int index;
	};

	// makes the path of the compared value longer as long as it exists
	class PathScope
	{
	public:
		PathScope( StructComparison &comparison, PathStep step ) : m_path( comparison.m_path ) { m_path.push_back( step ); }
		~PathScope() { m_path.pop_back(); }
		void SetIndex( int index ) { m_path.back().index = index; }
		PathScope( const PathScope & ) = delete;
		PathScope &operator=( const PathScope & ) = delete;

	private:
		std::vector< PathStep > &m_path;
	};

	// what follows from the table of a structure
	struct StructLayout
	{
		bool isUnion = false;		// only one of the members is used
		bool isPlain = true;		// equal objects have equal bytes
		bool hasOpenEnd = false;	// how much of the object there is depends on its values
		std::vector< std::pair< size_t, size_t > > gaps;	// bytes without a member, start and end
	};

	struct ObjectKey
	{
		const TypeInfo *type;
		const void *a;
		const void *b;		// null for an object of one file
		int count;

		bool operator==( const ObjectKey &other ) const = default;
	};

	struct ObjectHash
	{
		size_t operator()( const ObjectKey &key ) const;
	};

	// the first pointer to an object
	struct FirstUse
	{
		const std::string *asset;
		const std::string *path;

		std::string Text() const { return *asset + " :: " + *path; }
	};

	// the object of the other file with the same place
	struct Partner
	{
		const void *object;
		FirstUse use;
	};

	struct SharedData
	{
		uint32_t offsetA;
		uint32_t offsetB;
		FirstUse use;
	};

	using PartnerMap = std::unordered_map< ObjectKey, Partner, ObjectHash >;

	void CompareValue( const TypeInfo &type, const char *a, const char *b );
	void CompareStructure( const TypeInfo &type, const char *a, const char *b );
	void CompareUnion( const TypeInfo &type, const StructLayout &layout, const char *a, const char *b );
	void CompareMember( const StructMember &member, const char *a, const char *b );
	void CompareElements( const TypeInfo &type, const char *a, int countA, const char *b, int countB );
	bool HasOtherOrder( const TypeInfo &type, const char *a, const char *b, int count );	// both arrays have the same structures
	void CompareObjects( const TypeInfo &type, const void *a, int countA, const void *b, int countB, bool isArray );
	void CompareRuntimePointers( const StructMember &member, const char *a, const char *b );
	void CompareCharacters( const char *a, const char *b, size_t size );
	void CompareTexts( const char *a, const char *b );
	void CompareScriptStrings( unsigned int a, unsigned int b );
	void CompareAssetNames( XAssetType type, void *a, void *b );
	void CompareBytes( const char *a, const char *b, size_t size );
	bool CompareNull( const void *a, const void *b );	// true if both have something to compare

	// Pointers that share an object in one file must do so in the other one.
	void TrackTarget( const TypeInfo &type, const void *a, const void *b );

	template< typename Describe >
	void AddDifference( const Describe &describe );		// describe( 0 ) is the text for the first file, describe( 1 ) for the second
	void AddUndefined( const char *a, const char *b, size_t size, const char *reason );
	void AddToFile( CompareDifferences &differences, std::string a, std::string b, const char *note );

	int AssetNumber() const { return static_cast< int >( m_assetNames.size() ); }
	int Evaluate( int ( *expression )( const EnclosingObjects &objects ), int side ) const;
	const StructMember *UsedMember( const TypeInfo &type, int side ) const;
	bool IsPlain( const TypeInfo &type );
	const StructLayout &LayoutOf( const TypeInfo &type );
	std::string PathText() const;

	const LoadedZone &m_zoneA;
	const LoadedZone &m_zoneB;
	const size_t m_maxSamples;
	CompareReport &m_report;

	AssetComparison *m_asset = nullptr;
	std::vector< PathStep > m_path;
	std::vector< EnclosingObjects::Entry > m_enclosing;
	uint32_t m_changes = 0;					// all differences so far
	std::unordered_map< const TypeInfo *, StructLayout > m_layouts;
	std::unordered_map< ObjectKey, int, ObjectHash > m_compared;	// objects without a difference, or the number of the asset that reported them

	std::deque< std::string > m_assetNames;		// type and name of all assets up to now
	std::deque< std::string > m_paths;			// the ones of FirstUse
	PartnerMap m_partnersOfA;
	PartnerMap m_partnersOfB;
	std::array< std::vector< SharedData >, MAX_XFILE_COUNT > m_sharedData;
};

#endif

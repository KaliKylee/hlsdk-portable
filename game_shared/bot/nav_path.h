#ifndef _NAV_PATH_H_
#define _NAV_PATH_H_

#pragma warning( disable : 4530 )

#include "nav_area.h"
#include "bot_util.h"

class CImprov;

class CNavPath
{
public:
	CNavPath( void )
	{
		m_segmentCount = 0;
	}

	struct PathSegment
	{
		CNavArea *area;
		NavTraverseType how;
		Vector pos;
		const CNavLadder *ladder;
	};

	const PathSegment * operator[] ( int i )	{ return (i >= 0 && i < m_segmentCount) ? &m_path[i] : NULL; }
	int GetSegmentCount( void ) const			{ return m_segmentCount; }
	const Vector &GetEndpoint( void ) const		{ return m_path[ m_segmentCount-1 ].pos; }
	bool IsAtEnd( const Vector &pos ) const;

	float GetLength( void ) const;
	bool GetPointAlongPath( float distAlong, Vector *pointOnPath ) const;

	int GetSegmentIndexAlongPath( float distAlong ) const;

	bool IsValid( void ) const		{ return (m_segmentCount > 0); }
	void Invalidate( void )				{ m_segmentCount = 0; }

	void Draw( void );

	bool FindClosestPointOnPath( const Vector *worldPos, int startIndex, int endIndex, Vector *close ) const;

	void Optimize( void );

	template< typename CostFunctor >
	bool Compute( const Vector *start, const Vector *goal, CostFunctor &costFunc )
	{
		Invalidate();

		if (start == NULL || goal == NULL)
			return false;

		CNavArea *startArea = TheNavAreaGrid.GetNearestNavArea( start );
		if (startArea == NULL)
			return false;

		CNavArea *goalArea = TheNavAreaGrid.GetNavArea( goal );

		if (startArea == goalArea)
		{
			BuildTrivialPath( start, goal );
			return true;
		}

		Vector pathEndPosition = *goal;
		if (goalArea)
			pathEndPosition.z = goalArea->GetZ( &pathEndPosition );
		else
			GetGroundHeight( &pathEndPosition, &pathEndPosition.z );

		CNavArea *closestArea;
		bool pathToGoalExists = NavAreaBuildPath( startArea, goalArea, goal, costFunc, &closestArea );

		CNavArea *effectiveGoalArea = (pathToGoalExists) ? goalArea : closestArea;

		int count = 0;
		CNavArea *area;
		for( area = effectiveGoalArea; area; area = area->GetParent() )
			++count;

		if (count > MAX_PATH_SEGMENTS-1)
			count = MAX_PATH_SEGMENTS-1;

		if (count == 0)
			return false;

		if (count == 1)
		{
			BuildTrivialPath( start, goal );
			return true;
		}

		m_segmentCount = count;
		for( area = effectiveGoalArea; count && area; area = area->GetParent() )
		{
			--count;
			m_path[ count ].area = area;
			m_path[ count ].how = area->GetParentHow();
		}

		if (ComputePathPositions() == false)
		{
			Invalidate();
			return false;
		}

		m_path[ m_segmentCount ].area = effectiveGoalArea;
		m_path[ m_segmentCount ].pos = pathEndPosition;
		m_path[ m_segmentCount ].ladder = NULL;
		m_path[ m_segmentCount ].how = NUM_TRAVERSE_TYPES;
		++m_segmentCount;

		return true;
	}

private:
	enum { MAX_PATH_SEGMENTS = 256 };
	PathSegment m_path[ MAX_PATH_SEGMENTS ];
	int m_segmentCount;

	bool ComputePathPositions( void );
	bool BuildTrivialPath( const Vector *start, const Vector *goal );

	int FindNextOccludedNode( int anchor );
};

class CStuckMonitor
{
public:
	CStuckMonitor( void );

	void Reset( void );
	void Update( CImprov *improv );
	bool IsStuck( void ) const			{ return m_isStuck; }

	float GetDuration( void ) const	{ return (m_isStuck) ? m_stuckTimer.GetElapsedTime() : 0.0f; }

private:
	bool m_isStuck;
	Vector m_stuckSpot;
	IntervalTimer m_stuckTimer;

	enum { MAX_VEL_SAMPLES = 5 };
	float m_avgVel[ MAX_VEL_SAMPLES ];
	int m_avgVelIndex;
	int m_avgVelCount;
	Vector m_lastCentroid;
	float m_lastTime;
};

class CNavPathFollower
{
public:
	CNavPathFollower( void );

	void SetImprov( CImprov *improv ) { m_improv = improv; }
	void SetPath( CNavPath *path ) { m_path = path; }

	void Reset( void );

	#define DONT_AVOID_OBSTACLES false
	void Update( float deltaT, bool avoidObstacles = true );
	void Debug( bool status )		{ m_isDebug = status; }

	bool IsStuck( void ) const		{ return m_stuckMonitor.IsStuck(); }
	void ResetStuck( void )			{ m_stuckMonitor.Reset(); }
	float GetStuckDuration( void ) const	{ return m_stuckMonitor.GetDuration(); }

	void FeelerReflexAdjustment( Vector *goalPosition, float height = -1.0f );

private:
	CImprov *m_improv;

	CNavPath *m_path;

	int m_segmentIndex;
	int m_behindIndex;
	Vector m_goal;

	bool m_isLadderStarted;

	bool m_isDebug;

	int FindOurPositionOnPath( Vector *close, bool local ) const;
	int FindPathPoint( float aheadRange, Vector *point, int *prevIndex );

	CStuckMonitor m_stuckMonitor;
};



#endif


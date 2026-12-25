#ifndef _NAV_NODE_H_
#define _NAV_NODE_H_

#include "nav.h"

class CNavNode
{
public:
	CNavNode( const Vector *pos, const Vector *normal, CNavNode *parent = NULL );

	static const CNavNode *GetNode( const Vector *pos );

	CNavNode *GetConnectedNode( NavDirType dir ) const;
	const Vector *GetPosition( void ) const;
	const Vector *GetNormal( void ) const							{ return &m_normal; }
	unsigned int GetID( void ) const									{ return m_id; }

	static CNavNode *GetFirst( void )									{ return m_list; }
	static unsigned int GetListLength( void )					{ return m_listLength; }
	CNavNode *GetNext( void )													{ return m_next; }

	void ConnectTo( CNavNode *node, NavDirType dir );
	CNavNode *GetParent( void ) const;

	void MarkAsVisited( NavDirType dir );
	BOOL HasVisited( NavDirType dir );
	BOOL IsBiLinked( NavDirType dir ) const;
	BOOL IsClosedCell( void ) const;

	void Cover( void )								{ m_isCovered = true; }
	BOOL IsCovered( void ) const			{ return m_isCovered; }

	void AssignArea( CNavArea *area );
	CNavArea *GetArea( void ) const;

	void SetAttributes( unsigned char bits )		{ m_attributeFlags = bits; }
	unsigned char GetAttributes( void ) const		{ return m_attributeFlags; }

private:
	friend void DestroyNavigationMap( void );

	Vector m_pos;
	Vector m_normal;
	CNavNode *m_to[ NUM_DIRECTIONS ];
	unsigned int m_id;
	unsigned char m_attributeFlags;

	static CNavNode *m_list;
	static unsigned int m_listLength;
	CNavNode *m_next;

	unsigned char m_visited;
	CNavNode *m_parent;
	BOOL m_isCovered;
	CNavArea *m_area;
};

inline CNavNode *CNavNode::GetConnectedNode( NavDirType dir ) const
{
	return m_to[ dir ];
}

inline const Vector *CNavNode::GetPosition( void ) const
{
	return &m_pos;
}

inline CNavNode *CNavNode::GetParent( void ) const
{
	return m_parent;
}

inline void CNavNode::MarkAsVisited( NavDirType dir )
{
	m_visited |= (1 << dir);
}

inline BOOL CNavNode::HasVisited( NavDirType dir )
{
	if (m_visited & (1 << dir))
		return true;

	return false;
}

inline void CNavNode::AssignArea( CNavArea *area )
{
	m_area = area;
}

inline CNavArea *CNavNode::GetArea( void ) const
{
	return m_area;
}


#endif

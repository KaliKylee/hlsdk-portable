#pragma warning( disable : 4530 )
#pragma warning( disable : 4786 )

#include <list>
#include <vector>
#include <algorithm>

#include <fcntl.h>
#include <sys/stat.h>
#include <assert.h>

#ifdef _WIN32
#include <io.h>

#else
#include <unistd.h>
#define _write write
#define _close close
#define MAX_OSPATH PATH_MAX
#endif

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "gamerules.h"

#include "bot_util.h"

#include "cs_bot.h"
#include "cs_bot_manager.h"

#include "nav.h"
#include "nav_node.h"
#include "nav_area.h"


class PlaceDirectory
{
public:

	typedef unsigned short EntryType;

	void Reset( void )
	{
		m_directory.clear();
	}

	bool IsKnown( Place place ) const
	{
		std::vector<Place>::const_iterator it = std::find( m_directory.begin(), m_directory.end(), place );

		return (it != m_directory.end());
	}

	EntryType GetEntry( Place place ) const
	{
		if (place == UNDEFINED_PLACE)
			return 0;

		std::vector<Place>::const_iterator it = std::find( m_directory.begin(), m_directory.end(), place );

		if (it == m_directory.end())
		{
			assert( false && "PlaceDirectory::GetEntry failure" );
			return 0;
		}

		return 1 + (it - m_directory.begin());
	}

	void AddPlace( Place place )
	{
		if (place == UNDEFINED_PLACE)
			return;

		assert( place < 1000 );

		if (IsKnown( place ))
			return;

		m_directory.push_back( place );
	}

	Place EntryToPlace( EntryType entry ) const
	{
		if (entry == 0)
			return UNDEFINED_PLACE;

		int i = entry-1;

		if (i > m_directory.size())
		{
			assert( false && "PlaceDirectory::EntryToPlace: Invalid entry" );
			return UNDEFINED_PLACE;
		}

		return m_directory[ i ];
	}

	void Save( int fd )
	{
		EntryType count = m_directory.size();
		_write( fd, &count, sizeof(EntryType) );

		std::vector<Place>::iterator it;
		for( it = m_directory.begin(); it != m_directory.end(); ++it )
		{
			const char *placeName = TheBotPhrases->IDToName( *it );

			unsigned short len = strlen(placeName)+1;
			_write( fd, &len, sizeof(unsigned short) );
			_write( fd, placeName, len );
		}
	}

	void Load( SteamFile *file )
	{
		EntryType count;
		file->Read( &count, sizeof(EntryType) );

		m_directory.reserve( count );

		char placeName[256];
		unsigned short len;
		for( int i=0; i<count; ++i )
		{
			file->Read( &len, sizeof(unsigned short) );
			file->Read( placeName, len );

			AddPlace( TheBotPhrases->NameToID( placeName ) );
		}
	}

private:
	std::vector<Place> m_directory;
};

static PlaceDirectory placeDirectory;


char *GetBspFilename( const char *navFilename )
{
	static char bspFilename[256];

	sprintf( bspFilename, "maps\\%s.bsp", STRING( gpGlobals->mapname ) );

	int len = strlen( bspFilename );
	if (len < 3)
		return NULL;

	bspFilename[ len-3 ] = 'b';
	bspFilename[ len-2 ] = 's';
	bspFilename[ len-1 ] = 'p';

	return bspFilename;
}

void CNavArea::Save( FILE *fp ) const
{
	fprintf( fp, "v  %f %f %f\n", m_extent.lo.x, m_extent.lo.y, m_extent.lo.z );
	fprintf( fp, "v  %f %f %f\n", m_extent.hi.x, m_extent.lo.y, m_neZ );
	fprintf( fp, "v  %f %f %f\n", m_extent.hi.x, m_extent.hi.y, m_extent.hi.z );
	fprintf( fp, "v  %f %f %f\n", m_extent.lo.x, m_extent.hi.y, m_swZ );

	static int base = 1;
	fprintf( fp, "\n\ng %04dArea%s%s%s%s\n", m_id, 
																			(GetAttributes() & NAV_CROUCH) ? "CROUCH" : "",
																			(GetAttributes() & NAV_JUMP) ? "JUMP" : "",
																			(GetAttributes() & NAV_PRECISE) ? "PRECISE" : "",
																			(GetAttributes() & NAV_NO_JUMP) ? "NO_JUMP" : "" );
	fprintf( fp, "f %d %d %d %d\n\n", base, base+1, base+2, base+3 );
	base += 4;
}

void CNavArea::Save( int fd, unsigned int version )
{
	_write( fd, &m_id, sizeof(unsigned int) );

	_write( fd, &m_attributeFlags, sizeof(unsigned char) );

	_write( fd, &m_extent, 6*sizeof(float) );

	_write( fd, &m_neZ, sizeof(float) );
	_write( fd, &m_swZ, sizeof(float) );

	for( int d=0; d<NUM_DIRECTIONS; d++ )
	{
		unsigned int count = m_connect[d].size();
		_write( fd, &count, sizeof(unsigned int) );

		NavConnectList::const_iterator iter;
		for( iter = m_connect[d].begin(); iter != m_connect[d].end(); ++iter )
		{
			NavConnect connect = *iter;
			_write( fd, &connect.area->m_id, sizeof(unsigned int) );
		}
	}

	unsigned char count;
	if (m_hidingSpotList.size() > 255)
	{
		count = 255;
		CONSOLE_ECHO( "Warning: NavArea #%d: Truncated hiding spot list to 255\n", m_id );
	}
	else
	{
		count = m_hidingSpotList.size();
	}
	_write( fd, &count, sizeof(unsigned char) );

	unsigned int saveCount = 0;
	for( HidingSpotList::iterator iter = m_hidingSpotList.begin(); iter != m_hidingSpotList.end(); ++iter )
	{
		HidingSpot *spot = *iter;

		spot->Save( fd, version );

		if (++saveCount == count)
			break;
	}

	_write( fd, &m_approachCount, sizeof(unsigned char) );
	if (cv_bot_debug.value > 0.0f)
		CONSOLE_ECHO( "  m_approachCount = %d\n", m_approachCount );

	unsigned char type;
	unsigned int zero = 0;
	for( int a=0; a<m_approachCount; ++a )
	{
		if (m_approach[a].here.area)
			_write( fd, &m_approach[a].here.area->m_id, sizeof(unsigned int) );
		else
			_write( fd, &zero, sizeof(unsigned int) );

		if (m_approach[a].prev.area)
			_write( fd, &m_approach[a].prev.area->m_id, sizeof(unsigned int) );
		else
			_write( fd, &zero, sizeof(unsigned int) );
		type = (unsigned char)m_approach[a].prevToHereHow;
		_write( fd, &type, sizeof(unsigned char) );

		if (m_approach[a].next.area)
			_write( fd, &m_approach[a].next.area->m_id, sizeof(unsigned int) );
		else
			_write( fd, &zero, sizeof(unsigned int) );
		type = (unsigned char)m_approach[a].hereToNextHow;
		_write( fd, &type, sizeof(unsigned char) );
	}

	{
		unsigned int count = m_spotEncounterList.size();
		_write( fd, &count, sizeof(unsigned int) );

		if (cv_bot_debug.value > 0.0f)
			CONSOLE_ECHO( "  m_spotEncounterList.size() = %d\n", count );

		SpotEncounter *e;
		for( SpotEncounterList::iterator iter = m_spotEncounterList.begin(); iter != m_spotEncounterList.end(); ++iter )
		{
			e = &(*iter);

			if (e->from.area)
				_write( fd, &e->from.area->m_id, sizeof(unsigned int) );
			else
				_write( fd, &zero, sizeof(unsigned int) );

			unsigned char dir = e->fromDir;
			_write( fd, &dir, sizeof(unsigned char) );

			if (e->to.area)
				_write( fd, &e->to.area->m_id, sizeof(unsigned int) );
			else
				_write( fd, &zero, sizeof(unsigned int) );

			dir = e->toDir;
			_write( fd, &dir, sizeof(unsigned char) );

			unsigned char spotCount;
			if (e->spotList.size() > 255)
			{
				spotCount = 255;
				CONSOLE_ECHO( "Warning: NavArea #%d: Truncated encounter spot list to 255\n", m_id );
			}
			else
			{
				spotCount = e->spotList.size();
			}
			_write( fd, &spotCount, sizeof(unsigned char) );

			saveCount = 0;
			for( SpotOrderList::iterator oiter = e->spotList.begin(); oiter != e->spotList.end(); ++oiter )
			{
				SpotOrder *order = &(*oiter);

				unsigned int id = (order->spot) ? order->spot->GetID() : 0;
				_write( fd, &id, sizeof(unsigned int) );

				unsigned char t = 255 * order->t;
				_write( fd, &t, sizeof(unsigned char) );

				if (++saveCount == spotCount)
					break;
			}
		}
	}

	PlaceDirectory::EntryType entry = placeDirectory.GetEntry( GetPlace() );
	_write( fd, &entry, sizeof(entry) );

}

void CNavArea::Load( SteamFile *file, unsigned int version )
{
	file->Read( &m_id, sizeof(unsigned int) );

	if (m_id >= m_nextID)
		m_nextID = m_id+1;

	file->Read( &m_attributeFlags, sizeof(unsigned char) );

	file->Read( &m_extent, 6*sizeof(float) );

	m_center.x = (m_extent.lo.x + m_extent.hi.x)/2.0f;
	m_center.y = (m_extent.lo.y + m_extent.hi.y)/2.0f;
	m_center.z = (m_extent.lo.z + m_extent.hi.z)/2.0f;

	file->Read( &m_neZ, sizeof(float) );
	file->Read( &m_swZ, sizeof(float) );

	for( int d=0; d<NUM_DIRECTIONS; d++ )
	{
		unsigned int count;
		file->Read( &count, sizeof(unsigned int) );

		for( unsigned int i=0; i<count; ++i )
		{
			NavConnect connect;
			file->Read( &connect.id, sizeof(unsigned int) );

			m_connect[d].push_back( connect );
		}
	}

	unsigned char hidingSpotCount;
	file->Read( &hidingSpotCount, sizeof(unsigned char) );

	if (version == 1)
	{
		Vector pos;
		for( int h=0; h<hidingSpotCount; ++h )
		{
			file->Read( &pos, 3 * sizeof(float) );

			HidingSpot *spot = new HidingSpot( &pos, HidingSpot::IN_COVER );

			m_hidingSpotList.push_back( spot );
		}
	}
	else
	{
		for( int h=0; h<hidingSpotCount; ++h )
		{
			HidingSpot *spot = new HidingSpot;

			spot->Load( file, version );

			m_hidingSpotList.push_back( spot );
		}
	}

	file->Read( &m_approachCount, sizeof(unsigned char) );

	unsigned char type;
	for( int a=0; a<m_approachCount; ++a )
	{
		file->Read( &m_approach[a].here.id, sizeof(unsigned int) );

		file->Read( &m_approach[a].prev.id, sizeof(unsigned int) );
		file->Read( &type, sizeof(unsigned char) );
		m_approach[a].prevToHereHow = (NavTraverseType)type;

		file->Read( &m_approach[a].next.id, sizeof(unsigned int) );
		file->Read( &type, sizeof(unsigned char) );
		m_approach[a].hereToNextHow = (NavTraverseType)type;
	}


	unsigned int count;
	file->Read( &count, sizeof(unsigned int) );

	if (version < 3)
	{
		for( unsigned int e=0; e<count; ++e )
		{
			SpotEncounter encounter;

			file->Read( &encounter.from.id, sizeof(unsigned int) );
			file->Read( &encounter.to.id, sizeof(unsigned int) );

			file->Read( &encounter.path.from.x, 3 * sizeof(float) );
			file->Read( &encounter.path.to.x, 3 * sizeof(float) );

			unsigned char spotCount;
			file->Read( &spotCount, sizeof(unsigned char) );

			for( int s=0; s<spotCount; ++s )
			{
				Vector pos;
				file->Read( &pos, 3*sizeof(float) );
				file->Read( &pos, sizeof(float) );
			}
		}
		return;
	}

	for( unsigned int e=0; e<count; ++e )
	{
		SpotEncounter encounter;

		file->Read( &encounter.from.id, sizeof(unsigned int) );

		unsigned char dir;
		file->Read( &dir, sizeof(unsigned char) );
		encounter.fromDir = static_cast<NavDirType>( dir );

		file->Read( &encounter.to.id, sizeof(unsigned int) );

		file->Read( &dir, sizeof(unsigned char) );
		encounter.toDir = static_cast<NavDirType>( dir );

		unsigned char spotCount;
		file->Read( &spotCount, sizeof(unsigned char) );

		SpotOrder order;
		for( int s=0; s<spotCount; ++s )
		{
			file->Read( &order.id, sizeof(unsigned int) );

			unsigned char t;
			file->Read( &t, sizeof(unsigned char) );

			order.t = (float)t/255.0f;

			encounter.spotList.push_back( order );
		}

		m_spotEncounterList.push_back( encounter );
	}

	if (version < 5)
		return;

	PlaceDirectory::EntryType entry;
	file->Read( &entry, sizeof(entry) );

	SetPlace( placeDirectory.EntryToPlace( entry ) );
}

NavErrorType CNavArea::PostLoad( void )
{
	NavErrorType error = NAV_OK;

	for( int d=0; d<NUM_DIRECTIONS; d++ )
	{
		NavConnectList::iterator iter;
		for( iter = m_connect[d].begin(); iter != m_connect[d].end(); ++iter )
		{
			NavConnect *connect = &(*iter);

			unsigned int id = connect->id;
			connect->area = TheNavAreaGrid.GetNavAreaByID( id );
			if (id && connect->area == NULL)
			{
				CONSOLE_ECHO( "ERROR: Corrupt navigation data. Cannot connect Navigation Areas.\n" );
				error = NAV_CORRUPT_DATA;
			}
		}		
	}

	for( int a=0; a<m_approachCount; ++a )
	{
		m_approach[a].here.area = TheNavAreaGrid.GetNavAreaByID( m_approach[a].here.id );
		if (m_approach[a].here.id && m_approach[a].here.area == NULL)
		{
			CONSOLE_ECHO( "ERROR: Corrupt navigation data. Missing Approach Area (here).\n" );
			error = NAV_CORRUPT_DATA;
		}

		m_approach[a].prev.area = TheNavAreaGrid.GetNavAreaByID( m_approach[a].prev.id );
		if (m_approach[a].prev.id && m_approach[a].prev.area == NULL)
		{
			CONSOLE_ECHO( "ERROR: Corrupt navigation data. Missing Approach Area (prev).\n" );
			error = NAV_CORRUPT_DATA;
		}

		m_approach[a].next.area = TheNavAreaGrid.GetNavAreaByID( m_approach[a].next.id );
		if (m_approach[a].next.id && m_approach[a].next.area == NULL)
		{
			CONSOLE_ECHO( "ERROR: Corrupt navigation data. Missing Approach Area (next).\n" );
			error = NAV_CORRUPT_DATA;
		}
	}

	SpotEncounter *e;
	for( SpotEncounterList::iterator iter = m_spotEncounterList.begin(); iter != m_spotEncounterList.end(); ++iter )
	{
		e = &(*iter);

		e->from.area = TheNavAreaGrid.GetNavAreaByID( e->from.id );
		if (e->from.area == NULL)
		{
			CONSOLE_ECHO( "ERROR: Corrupt navigation data. Missing \"from\" Navigation Area for Encounter Spot.\n" );
			error = NAV_CORRUPT_DATA;
		}

		e->to.area = TheNavAreaGrid.GetNavAreaByID( e->to.id );
		if (e->to.area == NULL)
		{
			CONSOLE_ECHO( "ERROR: Corrupt navigation data. Missing \"to\" Navigation Area for Encounter Spot.\n" );
			error = NAV_CORRUPT_DATA;
		}

		if (e->from.area && e->to.area)
		{
			float halfWidth;
			ComputePortal( e->to.area, e->toDir, &e->path.to, &halfWidth );
			ComputePortal( e->from.area, e->fromDir, &e->path.from, &halfWidth );

			const float eyeHeight = HalfHumanHeight;
			e->path.from.z = e->from.area->GetZ( &e->path.from ) + eyeHeight;
			e->path.to.z = e->to.area->GetZ( &e->path.to ) + eyeHeight;
		}

		for( SpotOrderList::iterator oiter = e->spotList.begin(); oiter != e->spotList.end(); ++oiter )
		{
			SpotOrder *order = &(*oiter);

			order->spot = GetHidingSpotByID( order->id );
			if (order->spot == NULL)
			{
				CONSOLE_ECHO( "ERROR: Corrupt navigation data. Missing Hiding Spot\n" );
				error = NAV_CORRUPT_DATA;
			}
		}
	}

	for( NavAreaList::iterator oiter = TheNavAreaList.begin(); oiter != TheNavAreaList.end(); ++oiter )
	{
		CNavArea *area = *oiter;

		if (area == this)
			continue;

		if (IsOverlapping( area ))
			m_overlapList.push_back( area );
	}

	return error;
}


inline void COM_FixSlashes( char *pname )
{
#ifdef _WIN32
	while ( *pname ) 
	{
		if ( *pname == '/' )
			*pname = '\\';
		pname++;
	}
#else
	while ( *pname ) 
	{
		if ( *pname == '\\' )
			*pname = '/';
		pname++;
	}
#endif
}

bool SaveNavigationMap( const char *filename )
{
	if (filename == NULL)
		return false;

	COM_FixSlashes( const_cast<char *>(filename) );

#ifdef WIN32
	int fd = _open( filename, _O_BINARY | _O_CREAT | _O_WRONLY, _S_IREAD | _S_IWRITE );
#else
#define _write write
	int fd = creat( filename, S_IRUSR | S_IWUSR | S_IRGRP );
#endif

	if (fd < 0)
		return false;

	unsigned int magic = NAV_MAGIC_NUMBER;
	_write( fd, &magic, sizeof(unsigned int) );

	unsigned int version = 5;
	_write( fd, &version, sizeof(unsigned int) );


	char *bspFilename = GetBspFilename( filename );
	if (bspFilename == NULL)
		return false;

	unsigned int bspSize = (unsigned int)GET_FILE_SIZE( bspFilename );
	CONSOLE_ECHO( "Size of bsp file '%s' is %u bytes.\n", bspFilename, bspSize );

	_write( fd, &bspSize, sizeof(unsigned int) );


	placeDirectory.Reset();

	NavAreaList::iterator it;
	for( it = TheNavAreaList.begin(); it != TheNavAreaList.end(); ++it )
	{
		CNavArea *area = *it;

		Place place = area->GetPlace();

		if (place)
		{
			placeDirectory.AddPlace( place );
		}
	}

	placeDirectory.Save( fd );


	unsigned int count = TheNavAreaList.size();
	_write( fd, &count, sizeof(unsigned int) );

	for( it = TheNavAreaList.begin(); it != TheNavAreaList.end(); ++it )
	{
		CNavArea *area = *it;

		area->Save( fd, version );
	}

	_close( fd );


#ifdef _WIN32
	FILE *fp = fopen( "c:\\tmp\\nav.obj", "w" );
	if (fp)
	{
		for( NavAreaList::iterator iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
			(*iter)->Save( fp );

		fclose( fp );
	}
#endif


	return true;
}


void LoadLocationFile( const char *filename )
{
	char locFilename[256];
	strcpy( locFilename, filename );

	char *dot = strchr( locFilename, '.' );
	if (dot)
	{
		strcpy( dot, ".loc" );

		int locDataLength;
		char *locDataFile = (char *)LOAD_FILE_FOR_ME( const_cast<char *>( locFilename ), &locDataLength );
		char *locData = locDataFile;

		if (locData)
		{
			CONSOLE_ECHO( "Loading legacy 'location file' '%s'\n", locFilename );

			locData = MP_COM_Parse( locData );
			int dirSize = atoi( MP_COM_GetToken() );

			if (dirSize)
			{
				std::vector<unsigned int> directory;

				directory.reserve( dirSize );

				for( int i=0; i<dirSize; ++i )
				{
					locData = MP_COM_Parse( locData );
					directory.push_back( TheBotPhrases->NameToID( MP_COM_GetToken() ) );
				}

				unsigned int areaID, locDirIndex;
				while(true)
				{
					locData = MP_COM_Parse( locData );
					if (locData == NULL)
						break;

					areaID = atoi( MP_COM_GetToken() );

					locData = MP_COM_Parse( locData );
					locDirIndex = atoi( MP_COM_GetToken() );

					CNavArea *area = TheNavAreaGrid.GetNavAreaByID( areaID );
					unsigned int place = (locDirIndex > 0) ? directory[ locDirIndex-1 ] : UNDEFINED_PLACE;

					if (area)
						area->SetPlace( place );
				}
			}

			FREE_FILE( locDataFile );
		}
	}
}


void SanityCheckNavigationMap( const char *mapName )
{
	if ( !mapName )
	{
		CONSOLE_ECHO( "ERROR: navigation file not specified.\n" );
		return;
	}

	const int BufLen = MAX_OSPATH;
	char bspFilename[MAX_OSPATH];
	char navFilename[MAX_OSPATH];
	snprintf( bspFilename, MAX_OSPATH, "maps\\%s.bsp", mapName );
	snprintf( navFilename, MAX_OSPATH, "maps\\%s.nav", mapName );

	SteamFile navFile( navFilename );

	if (!navFile.IsValid())
	{
		CONSOLE_ECHO( "ERROR: navigation file %s does not exist.\n", navFilename );
		return;
	}

	bool result;
	unsigned int magic;
	result = navFile.Read( &magic, sizeof(unsigned int) );
	if (!result || magic != NAV_MAGIC_NUMBER)
	{
		CONSOLE_ECHO( "ERROR: Invalid navigation file '%s'.\n", navFilename );
		return;
	}

	unsigned int version;
	result = navFile.Read( &version, sizeof(unsigned int) );
	if (!result || version > 5)
	{
		CONSOLE_ECHO( "ERROR: Unknown version in navigation file %s.\n", navFilename );
		return;
	}

	if (version >= 4)
	{
		unsigned int saveBspSize;
		navFile.Read( &saveBspSize, sizeof(unsigned int) );

		if (bspFilename == NULL)
		{
			CONSOLE_ECHO( "ERROR: No map corresponds to navigation file %s.\n", navFilename );
			return;
		}

		unsigned int bspSize = (unsigned int)GET_FILE_SIZE( bspFilename );

		if (bspSize != saveBspSize)
		{
			CONSOLE_ECHO( "ERROR: Out-of-date navigation data in navigation file %s.\n", navFilename );
			return;
		}
	}
	CONSOLE_ECHO( "navigation file %s passes the sanity check.\n", navFilename );
}

NavErrorType LoadNavigationMap( void )
{
	if (!TheNavAreaList.empty())
		return NAV_OK;

	char filename[256];
	sprintf( filename, "maps\\%s.nav", STRING( gpGlobals->mapname ) );


	DestroyNavigationMap();
	placeDirectory.Reset();

	CNavArea::m_nextID = 1;

	SteamFile navFile( filename );

	if (!navFile.IsValid())
		return NAV_CANT_ACCESS_FILE;

	bool result;
	unsigned int magic;
	result = navFile.Read( &magic, sizeof(unsigned int) );
	if (!result || magic != NAV_MAGIC_NUMBER)
	{
		CONSOLE_ECHO( "ERROR: Invalid navigation file '%s'.\n", filename );
		return NAV_INVALID_FILE;
	}

	unsigned int version;
	result = navFile.Read( &version, sizeof(unsigned int) );
	if (!result || version > 5)
	{
		CONSOLE_ECHO( "ERROR: Unknown navigation file version.\n" );
		return NAV_BAD_FILE_VERSION;
	}

	if (version >= 4)
	{
		unsigned int saveBspSize;
		navFile.Read( &saveBspSize, sizeof(unsigned int) );

		char *bspFilename = GetBspFilename( filename );
		if (bspFilename == NULL)
			return NAV_INVALID_FILE;

		unsigned int bspSize = (unsigned int)GET_FILE_SIZE( bspFilename );

		if (bspSize != saveBspSize)
		{
			char *msg = "*** WARNING ***\nThe AI navigation data is from a different version of this map.\nThe CPU players will likely not perform well.\n";
			HintMessageToAllPlayers( msg );
			CONSOLE_ECHO( "\n-----------------\n" );
			CONSOLE_ECHO( msg );
			CONSOLE_ECHO( "-----------------\n\n" );
		}
	}

	if (version >= 5)
	{
		placeDirectory.Load( &navFile );
	}

	unsigned int count;
	result = navFile.Read( &count, sizeof(unsigned int) );

	Extent extent;
	extent.lo.x = 9999999999.9f;
	extent.lo.y = 9999999999.9f;
	extent.hi.x = -9999999999.9f;
	extent.hi.y = -9999999999.9f;

	for( unsigned int i=0; i<count; ++i )
	{
		CNavArea *area = new CNavArea;
		area->Load( &navFile, version );
		TheNavAreaList.push_back( area );

		const Extent *areaExtent = area->GetExtent();

		if (areaExtent->lo.x >= areaExtent->hi.x || areaExtent->lo.y >= areaExtent->hi.y)
			CONSOLE_ECHO( "WARNING: Degenerate Navigation Area #%d at ( %g, %g, %g )\n", 
											area->GetID(), area->m_center.x, area->m_center.y, area->m_center.z );

		if (areaExtent->lo.x < extent.lo.x)
			extent.lo.x = areaExtent->lo.x;
		if (areaExtent->lo.y < extent.lo.y)
			extent.lo.y = areaExtent->lo.y;
		if (areaExtent->hi.x > extent.hi.x)
			extent.hi.x = areaExtent->hi.x;
		if (areaExtent->hi.y > extent.hi.y)
			extent.hi.y = areaExtent->hi.y;
	}

	TheNavAreaGrid.Initialize( extent.lo.x, extent.hi.x, extent.lo.y, extent.hi.y );

	NavAreaList::iterator iter;
	for( iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
		TheNavAreaGrid.AddNavArea( *iter );


	for( iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
	{
		CNavArea *area = *iter;
		area->PostLoad();
	}

	if (version < 5)
	{
		LoadLocationFile( filename );
	}

	BuildLadders();

	return NAV_OK;
}

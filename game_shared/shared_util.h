//========= Copyright � 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: dll-agnostic routines (no dll dependencies here)
//
// $NoKeywords: $
//=============================================================================

#ifndef SHARED_UTIL_H
#define SHARED_UTIL_H
#ifdef LINUX
#include <string.h>
#include <wchar.h>
#endif
#include <string.h>

char *SharedGetToken( void );

void SharedSetQuoteChar( char c );

const char *SharedParse( const char *data );

bool SharedTokenWaiting( const char *buffer );

inline char *CloneString( const char *str )
{
	if ( !str )
	{
		char *cloneStr = new char[1];
		cloneStr[0] = '\0';
		return cloneStr;
	}
	char *cloneStr = new char [ strlen(str)+1 ];
	strcpy( cloneStr, str );
	return cloneStr;
}

inline wchar_t *CloneWString( const wchar_t *str )
{
	if ( !str )
	{
		wchar_t *cloneStr = new wchar_t[1];
		cloneStr[0] = L'\0';
		return cloneStr;
	}
	wchar_t *cloneStr = new wchar_t [ wcslen(str)+1 ];
	wcscpy( cloneStr, str );
	return cloneStr;
}

char * BufPrintf(char *buf, int& len, const char *fmt, ...);

wchar_t * BufWPrintf(wchar_t *buf, int& len, const wchar_t *fmt, ...);

const wchar_t * NumAsWString( int val );

const char * NumAsString( int val );

char * SharedVarArgs(char *format, ...);

wchar_t * SharedWVarArgs(wchar_t *format, ...);

#ifdef CLIENT_DLL
wchar_t* SharedFindString( char *asciiIdentifier );
#endif

#endif

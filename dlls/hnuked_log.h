#ifndef HNUKED_LOG_H
#define HNUKED_LOG_H

#if defined( __GNUC__ )
void HNuked_Log( const char *fmt, ... ) __attribute__(( format( printf, 1, 2 ) ));
void HNuked_Breadcrumb( const char *fmt, ... ) __attribute__(( format( printf, 1, 2 ) ));
#else
void HNuked_Log( const char *fmt, ... );
void HNuked_Breadcrumb( const char *fmt, ... );
#endif

#endif

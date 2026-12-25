#ifndef HR_LOG_H
#define HR_LOG_H

#if defined( __GNUC__ )
void HR_Log( const char *fmt, ... ) __attribute__(( format( printf, 1, 2 ) ));
void HR_Breadcrumb( const char *fmt, ... ) __attribute__(( format( printf, 1, 2 ) ));
#else
void HR_Log( const char *fmt, ... );
void HR_Breadcrumb( const char *fmt, ... );
#endif

int HR_FlagExists( const char *name );
void HR_FlagSet( const char *name );

#endif

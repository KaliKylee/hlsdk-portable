#pragma once
#if !defined(EXPORTDEF_H)
#define EXPORTDEF_H
#if XASH_WIN32 || __CYGWIN__
	#if __GNUC__
		#define EXPORT __attribute__ ((dllexport))
	#else
		#define EXPORT __declspec(dllexport)
	#endif
#else
	#if __GNUC__ >= 4
		#define EXPORT __attribute__ ((visibility ("default")))
	#else
		#define EXPORT
	#endif
#endif
#define DLLEXPORT EXPORT
#define _DLLEXPORT EXPORT
#endif

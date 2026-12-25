/*
ps4_crtlib.c - startup code for PS4 modules (.prx)
Written by Xash3D FWGS contributors, 2026

SPDX-License-Identifier: Unlicense

This is free and unencumbered software released into the public domain.
See https://unlicense.org for details.
*/

#include <stdint.h>

__asm__(
	".pushsection \".data.sce_module_param\", \"aw\"\n"
	".align 8\n"
	"_sceModuleParam:\n"
	"	.quad 0x18\n"
	"	.quad 0x13C13F4BF\n"
	"	.quad 0x1000051\n"
	".popsection\n"
);

void *__dso_handle = &__dso_handle;
void *_sceLibc = 0;

extern void ( *__init_array_start[] )( void ) __attribute__(( weak, visibility( "hidden" )));
extern void ( *__init_array_end[] )( void ) __attribute__(( weak, visibility( "hidden" )));

static int ps4_module_initialized;

__attribute__(( visibility( "default" ))) void __ps4_module_init( void )
{
	if( ps4_module_initialized )
		return;

	ps4_module_initialized = 1;

	for( void ( **i )( void ) = __init_array_start; i != __init_array_end; i++ )
		( *i )( );
}

__attribute__(( visibility( "hidden" ))) int32_t module_start( int64_t args, const void *argp )
{
	(void)args;
	(void)argp;

	__ps4_module_init( );
	return 0;
}

__attribute__(( visibility( "hidden" ))) int32_t module_stop( int64_t args, const void *argp )
{
	(void)args;
	(void)argp;
	return 0;
}

int32_t _init( void )
{
	return 0;
}

int32_t _fini( void )
{
	return 0;
}

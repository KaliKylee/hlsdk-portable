#pragma once
#ifndef SAFE_SNPRINTF_H
#define SAFE_SNPRINTF_H
#include "build.h"
#ifdef __cplusplus
extern "C" {
#endif
#if XASH_WIN32
int safe_snprintf(char *buffer, int buffersize, const char *format, ...);
#else
#define safe_snprintf	snprintf
#endif
#ifdef __cplusplus
}
#endif
#endif

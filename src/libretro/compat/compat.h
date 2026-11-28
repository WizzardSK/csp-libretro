/* Included before every source of the libretro core: what the Visual C++
   build gets from its headers. */
#ifndef CSP_LIBRETRO_COMPAT_H
#define CSP_LIBRETRO_COMPAT_H
#include <limits.h>
#include <stdint.h>
#include <wchar.h>
#include <wctype.h>
#ifdef __cplusplus
#include <string>
#include <cctype>
#include <algorithm>
#endif
#ifndef _WIN32
typedef intptr_t LONG_PTR;
#ifndef VK_LSHIFT
#define VK_LSHIFT 0xa0
#endif
#endif
#endif

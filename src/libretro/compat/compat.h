/* Included before every source of the libretro core: what the Visual C++
   build gets from its headers. */
#ifndef CSP_LIBRETRO_COMPAT_H
#define CSP_LIBRETRO_COMPAT_H
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>
#include <wctype.h>
#ifdef __cplusplus
#include <string>
#include <cctype>
#include <algorithm>
#endif
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif
/* fopen and access that also take a path only RetroArch opens, through its
   VFS (Android's saf://): src/libretro/vfs_file.cpp */
FILE *csp_fopen(const char *path, const char *mode);
#ifndef _WIN32
int csp_access(const char *path, int mode);
#endif
#ifdef __cplusplus
}
#endif
#ifndef _WIN32
#define _tfopen csp_fopen
#define _taccess csp_access
typedef intptr_t LONG_PTR;
/* Visual C++ sized integer types (np21) and Windows' byte (svi3x8) */
#ifndef __int8
#define __int8 char
#define __int16 short
#define __int32 int
#define __int64 long long
#endif
#ifdef __cplusplus
typedef unsigned char byte;
#endif
#ifndef _snprintf
#define _snprintf snprintf
#endif
typedef int SOCKET;
#ifndef _isnan
#define _isnan isnan
#endif
/* the np21 CPU cores' calling convention */
#ifndef __fastcall
#define __fastcall
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#ifndef _sntprintf
#define _sntprintf snprintf
#endif
/* Windows virtual key codes (winuser.h): the VMs' keyboard tables use them */
#ifndef VK_LBUTTON
#define VK_LBUTTON 0x01
#endif
#ifndef VK_RBUTTON
#define VK_RBUTTON 0x02
#endif
#ifndef VK_CANCEL
#define VK_CANCEL 0x03
#endif
#ifndef VK_MBUTTON
#define VK_MBUTTON 0x04
#endif
#ifndef VK_BACK
#define VK_BACK 0x08
#endif
#ifndef VK_TAB
#define VK_TAB 0x09
#endif
#ifndef VK_CLEAR
#define VK_CLEAR 0x0C
#endif
#ifndef VK_RETURN
#define VK_RETURN 0x0D
#endif
#ifndef VK_SHIFT
#define VK_SHIFT 0x10
#endif
#ifndef VK_CONTROL
#define VK_CONTROL 0x11
#endif
#ifndef VK_MENU
#define VK_MENU 0x12
#endif
#ifndef VK_PAUSE
#define VK_PAUSE 0x13
#endif
#ifndef VK_CAPITAL
#define VK_CAPITAL 0x14
#endif
#ifndef VK_KANA
#define VK_KANA 0x15
#endif
#ifndef VK_HANGUL
#define VK_HANGUL 0x15
#endif
#ifndef VK_JUNJA
#define VK_JUNJA 0x17
#endif
#ifndef VK_FINAL
#define VK_FINAL 0x18
#endif
#ifndef VK_HANJA
#define VK_HANJA 0x19
#endif
#ifndef VK_KANJI
#define VK_KANJI 0x19
#endif
#ifndef VK_ESCAPE
#define VK_ESCAPE 0x1B
#endif
#ifndef VK_CONVERT
#define VK_CONVERT 0x1C
#endif
#ifndef VK_NONCONVERT
#define VK_NONCONVERT 0x1D
#endif
#ifndef VK_ACCEPT
#define VK_ACCEPT 0x1E
#endif
#ifndef VK_MODECHANGE
#define VK_MODECHANGE 0x1F
#endif
#ifndef VK_SPACE
#define VK_SPACE 0x20
#endif
#ifndef VK_PRIOR
#define VK_PRIOR 0x21
#endif
#ifndef VK_NEXT
#define VK_NEXT 0x22
#endif
#ifndef VK_END
#define VK_END 0x23
#endif
#ifndef VK_HOME
#define VK_HOME 0x24
#endif
#ifndef VK_LEFT
#define VK_LEFT 0x25
#endif
#ifndef VK_UP
#define VK_UP 0x26
#endif
#ifndef VK_RIGHT
#define VK_RIGHT 0x27
#endif
#ifndef VK_DOWN
#define VK_DOWN 0x28
#endif
#ifndef VK_SELECT
#define VK_SELECT 0x29
#endif
#ifndef VK_PRINT
#define VK_PRINT 0x2A
#endif
#ifndef VK_EXECUTE
#define VK_EXECUTE 0x2B
#endif
#ifndef VK_SNAPSHOT
#define VK_SNAPSHOT 0x2C
#endif
#ifndef VK_INSERT
#define VK_INSERT 0x2D
#endif
#ifndef VK_DELETE
#define VK_DELETE 0x2E
#endif
#ifndef VK_HELP
#define VK_HELP 0x2F
#endif
#ifndef VK_LWIN
#define VK_LWIN 0x5B
#endif
#ifndef VK_RWIN
#define VK_RWIN 0x5C
#endif
#ifndef VK_APPS
#define VK_APPS 0x5D
#endif
#ifndef VK_SLEEP
#define VK_SLEEP 0x5F
#endif
#ifndef VK_NUMPAD0
#define VK_NUMPAD0 0x60
#endif
#ifndef VK_NUMPAD1
#define VK_NUMPAD1 0x61
#endif
#ifndef VK_NUMPAD2
#define VK_NUMPAD2 0x62
#endif
#ifndef VK_NUMPAD3
#define VK_NUMPAD3 0x63
#endif
#ifndef VK_NUMPAD4
#define VK_NUMPAD4 0x64
#endif
#ifndef VK_NUMPAD5
#define VK_NUMPAD5 0x65
#endif
#ifndef VK_NUMPAD6
#define VK_NUMPAD6 0x66
#endif
#ifndef VK_NUMPAD7
#define VK_NUMPAD7 0x67
#endif
#ifndef VK_NUMPAD8
#define VK_NUMPAD8 0x68
#endif
#ifndef VK_NUMPAD9
#define VK_NUMPAD9 0x69
#endif
#ifndef VK_MULTIPLY
#define VK_MULTIPLY 0x6A
#endif
#ifndef VK_ADD
#define VK_ADD 0x6B
#endif
#ifndef VK_SEPARATOR
#define VK_SEPARATOR 0x6C
#endif
#ifndef VK_SUBTRACT
#define VK_SUBTRACT 0x6D
#endif
#ifndef VK_DECIMAL
#define VK_DECIMAL 0x6E
#endif
#ifndef VK_DIVIDE
#define VK_DIVIDE 0x6F
#endif
#ifndef VK_F1
#define VK_F1 0x70
#endif
#ifndef VK_F2
#define VK_F2 0x71
#endif
#ifndef VK_F3
#define VK_F3 0x72
#endif
#ifndef VK_F4
#define VK_F4 0x73
#endif
#ifndef VK_F5
#define VK_F5 0x74
#endif
#ifndef VK_F6
#define VK_F6 0x75
#endif
#ifndef VK_F7
#define VK_F7 0x76
#endif
#ifndef VK_F8
#define VK_F8 0x77
#endif
#ifndef VK_F9
#define VK_F9 0x78
#endif
#ifndef VK_F10
#define VK_F10 0x79
#endif
#ifndef VK_F11
#define VK_F11 0x7A
#endif
#ifndef VK_F12
#define VK_F12 0x7B
#endif
#ifndef VK_F13
#define VK_F13 0x7C
#endif
#ifndef VK_F14
#define VK_F14 0x7D
#endif
#ifndef VK_F15
#define VK_F15 0x7E
#endif
#ifndef VK_F16
#define VK_F16 0x7F
#endif
#ifndef VK_F17
#define VK_F17 0x80
#endif
#ifndef VK_F18
#define VK_F18 0x81
#endif
#ifndef VK_F19
#define VK_F19 0x82
#endif
#ifndef VK_F20
#define VK_F20 0x83
#endif
#ifndef VK_F21
#define VK_F21 0x84
#endif
#ifndef VK_F22
#define VK_F22 0x85
#endif
#ifndef VK_F23
#define VK_F23 0x86
#endif
#ifndef VK_F24
#define VK_F24 0x87
#endif
#ifndef VK_NUMLOCK
#define VK_NUMLOCK 0x90
#endif
#ifndef VK_SCROLL
#define VK_SCROLL 0x91
#endif
#ifndef VK_LSHIFT
#define VK_LSHIFT 0xA0
#endif
#ifndef VK_RSHIFT
#define VK_RSHIFT 0xA1
#endif
#ifndef VK_LCONTROL
#define VK_LCONTROL 0xA2
#endif
#ifndef VK_RCONTROL
#define VK_RCONTROL 0xA3
#endif
#ifndef VK_LMENU
#define VK_LMENU 0xA4
#endif
#ifndef VK_RMENU
#define VK_RMENU 0xA5
#endif
#ifndef VK_OEM_1
#define VK_OEM_1 0xBA
#endif
#ifndef VK_OEM_PLUS
#define VK_OEM_PLUS 0xBB
#endif
#ifndef VK_OEM_COMMA
#define VK_OEM_COMMA 0xBC
#endif
#ifndef VK_OEM_MINUS
#define VK_OEM_MINUS 0xBD
#endif
#ifndef VK_OEM_PERIOD
#define VK_OEM_PERIOD 0xBE
#endif
#ifndef VK_OEM_2
#define VK_OEM_2 0xBF
#endif
#ifndef VK_OEM_3
#define VK_OEM_3 0xC0
#endif
#ifndef VK_OEM_4
#define VK_OEM_4 0xDB
#endif
#ifndef VK_OEM_5
#define VK_OEM_5 0xDC
#endif
#ifndef VK_OEM_6
#define VK_OEM_6 0xDD
#endif
#ifndef VK_OEM_7
#define VK_OEM_7 0xDE
#endif
#ifndef VK_OEM_8
#define VK_OEM_8 0xDF
#endif
#ifndef VK_OEM_AX
#define VK_OEM_AX 0xE1
#endif
#ifndef VK_OEM_102
#define VK_OEM_102 0xE2
#endif
#ifndef VK_PROCESSKEY
#define VK_PROCESSKEY 0xE5
#endif
#ifndef VK_OEM_ATTN
#define VK_OEM_ATTN 0xF0
#endif
#ifndef VK_OEM_FINISH
#define VK_OEM_FINISH 0xF1
#endif
#ifndef VK_OEM_COPY
#define VK_OEM_COPY 0xF2
#endif
#ifndef VK_OEM_AUTO
#define VK_OEM_AUTO 0xF3
#endif
#ifndef VK_OEM_ENLW
#define VK_OEM_ENLW 0xF4
#endif
#ifndef VK_OEM_BACKTAB
#define VK_OEM_BACKTAB 0xF5
#endif
#ifndef VK_ATTN
#define VK_ATTN 0xF6
#endif
#ifndef VK_CRSEL
#define VK_CRSEL 0xF7
#endif
#ifndef VK_EXSEL
#define VK_EXSEL 0xF8
#endif
#ifndef VK_EREOF
#define VK_EREOF 0xF9
#endif
#ifndef VK_PLAY
#define VK_PLAY 0xFA
#endif
#ifndef VK_ZOOM
#define VK_ZOOM 0xFB
#endif
#ifndef VK_NONAME
#define VK_NONAME 0xFC
#endif
#ifndef VK_PA1
#define VK_PA1 0xFD
#endif
#ifndef VK_OEM_CLEAR
#define VK_OEM_CLEAR 0xFE
#endif
#endif
#endif

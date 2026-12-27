// Indycompiled: force-included into every C file of the clang/MinGW build (PROJECT.md §5.3).
// MSVC's headers pull these in implicitly; upstream code relies on that (static_assert, FLT_MAX, ERANGE, EDOM).
#pragma once
#include <assert.h>
#include <errno.h>
#include <float.h>

#if defined(__APPLE__) && defined(__WCHAR_MAX__) && __WCHAR_MAX__ <= 0xffff
// iOS: with -fshort-wchar (16-bit wchar_t, the Windows layout) Apple's <wchar.h> poisons the C library's wide
// functions, as they take 32-bit wchar_t. The engine never calls them: j3dwin32.h maps every one it uses to its own
// J3D_ version (std/Posix/stdCrtCompat.c), and that #undef/#define of the names is what the poison refuses. So the
// header is read once here as if wchar_t were 32-bit (no poison); its include guard keeps it from being read again.
#pragma push_macro("__WCHAR_MAX__")
#undef __WCHAR_MAX__
#define __WCHAR_MAX__ 0x7fffffff
#include <wchar.h>
#include <wctype.h>
#pragma pop_macro("__WCHAR_MAX__")
#endif

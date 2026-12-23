/* seg_lua_bibliothek - Lua 5.4 (third_party/lua) in einer Datei, nur in den Stufen Wichtig und Alle.
 * Die Spielmodule werden mit -fpack-struct=1 uebersetzt, Lua braucht die uebliche Ausrichtung. */
#include "dsa_lua.h"
#if DSA_LUA
#pragma pack(push, 16)

#include "../third_party/lua/lprefix.h"
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LUA_CORE
#define LUA_LIB
#define ltable_c
#define lvm_c
#define luai_makeseed(L) 0u /* gleiche Reihenfolge in pairs() bei jedem Start, sonst waeren Replays nicht wiederholbar */
#include "../third_party/lua/luaconf.h"
#undef LUAI_FUNC
#undef LUAI_DDEC
#undef LUAI_DDEF
#define LUAI_FUNC static
#define LUAI_DDEC(def)
#define LUAI_DDEF static

#include "../third_party/lua/lzio.c"
#include "../third_party/lua/lctype.c"
#include "../third_party/lua/lopcodes.c"
#include "../third_party/lua/lmem.c"
#include "../third_party/lua/lundump.c"
#include "../third_party/lua/ldump.c"
#include "../third_party/lua/lstate.c"
#include "../third_party/lua/lgc.c"
#include "../third_party/lua/llex.c"
#include "../third_party/lua/lcode.c"
#include "../third_party/lua/lparser.c"
#include "../third_party/lua/ldebug.c"
#include "../third_party/lua/lfunc.c"
#include "../third_party/lua/lobject.c"
#include "../third_party/lua/ltm.c"
#include "../third_party/lua/lstring.c"
#include "../third_party/lua/ltable.c"
#include "../third_party/lua/ldo.c"
#include "../third_party/lua/lvm.c"
#include "../third_party/lua/lapi.c"
#include "../third_party/lua/lauxlib.c"
#include "../third_party/lua/lbaselib.c"
#include "../third_party/lua/lmathlib.c"
#include "../third_party/lua/lstrlib.c"
#include "../third_party/lua/ltablib.c"
#include "../third_party/lua/lutf8lib.c"

#pragma pack(pop)
#endif

/****************************************************************************************/
/*  Copyright (c) 2025-2026 Ray Den                                                         */
/*                                                                                      */
/*  Permission is hereby granted, free of charge, to any person obtaining a copy        */
/*  of this software and associated documentation files (the "Software"), to deal       */
/*  in the Software without restriction, including without limitation the rights        */
/*  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell           */
/*  copies of the Software, and to permit persons to whom the Software is               */
/*  furnished to do so, subject to the following conditions:                            */
/*                                                                                      */
/*  The above copyright notice and this permission notice shall be included in          */
/*  all copies or substantial portions of the Software.                                 */
/*                                                                                      */
/*  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR           */
/*  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,            */
/*  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE        */
/*  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER              */
/*  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,       */
/*  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN           */
/*  THE SOFTWARE.                                                                       */
/*                                                                                      */
/****************************************************************************************/

#ifndef _COLORS_C
#define _COLORS_C

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "../../lua/include/lua.h"
#include "../../lua/include/lauxlib.h"
#include "simply.h"

#define ANSI_BUF 48   /* enough for ESC [ 48 ; 2 ; three signed ints ; m */

/* ---------- hex parse: "#RRGGBB" or "RRGGBB" ---------- */
static inline int hex_digit(unsigned char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static inline int parse_hex6(const char *s, size_t n,
                             unsigned *r, unsigned *g, unsigned *b)
{
    if (n > 0 && s[0] == '#') {
        s++;
        n--;
    }

    if (n != 6)
        return -1;

    int h[6];

    for (int i = 0; i < 6; i++) {
        h[i] = hex_digit((unsigned char)s[i]);
        if (h[i] < 0)
            return -1;
    }

    *r = (unsigned)((h[0] << 4) | h[1]);
    *g = (unsigned)((h[2] << 4) | h[3]);
    *b = (unsigned)((h[4] << 4) | h[5]);

    return 0;
}

/* Fast path covers normal RGB channels; fallback preserves %d for any int. */
static inline char *append_int(char *p, int value)
{
    if (value >= 0 && value <= 255) {
        if (value >= 100) *p++ = (char)('0' + value / 100);
        if (value >= 10)  *p++ = (char)('0' + (value / 10) % 10);
        *p++ = (char)('0' + value % 10);
        return p;
    }

    unsigned int magnitude;
    if (value < 0) {
        *p++ = '-';
        magnitude = (unsigned int)(-(long long)value);
    } else {
        magnitude = (unsigned int)value;
    }

    char digits[10];
    int count = 0;
    do {
        digits[count++] = (char)('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude != 0);
    do {
        *p++ = digits[--count];
    } while (count != 0);
    return p;
}

static inline size_t build_ansi(char *buf, const char *fb, int r, int g, int b)
{
    char *p = buf;
    *p++ = '\033';
    *p++ = '[';
    *p++ = fb[0];
    *p++ = fb[1];
    *p++ = ';';
    *p++ = '2';
    *p++ = ';'; p = append_int(p, r);
    *p++ = ';'; p = append_int(p, g);
    *p++ = ';'; p = append_int(p, b);
    *p++ = 'm';
    return (size_t)(p - buf);
}

static int l_colorFromHex(lua_State *L)
{
    const char *fb = "38";
    size_t fblen = 2;
    int pushed_fb = 0;

    if (!lua_isnoneornil(L, 2) &&
        !(lua_isboolean(L, 2) && !lua_toboolean(L, 2)))
    {
        fb = luaL_tolstring(L, 2, &fblen);
        pushed_fb = 1;
    }

    if (!((fblen == 2 && memcmp(fb, "38", 2) == 0) ||
          (fblen == 2 && memcmp(fb, "48", 2) == 0)))
    {
        if (pushed_fb)
            lua_pop(L, 1);

        lua_pushnil(L);
        return 1;
    }

    int r = 0, g = 0, b = 0;
    int valid = 0;

    if (lua_type(L, 1) == LUA_TSTRING)
    {
        size_t len;
        const char *s = lua_tolstring(L, 1, &len);

        unsigned ur, ug, ub;

        if (parse_hex6(s, len, &ur, &ug, &ub) == 0)
        {
            r = (int)ur;
            g = (int)ug;
            b = (int)ub;
            valid = 1;
        }
    }

    else if (lua_type(L, 1) == LUA_TNUMBER)
    {
        lua_Number h = lua_tonumber(L, 1);

        if (isfinite((double)h) && h >= 0 && h <= 16777215)
        {
            unsigned int color = (unsigned int)h;

            r = (color >> 16) & 0xFF;
            g = (color >> 8) & 0xFF;
            b = color & 0xFF;

            valid = 1;
        }
    }

    else if (lua_type(L, 1) == LUA_TTABLE && lua_rawlen(L, 1) == 3)
    {
        /* Red */
        lua_getfield(L, 1, "r");
        if (lua_isnil(L, -1))
        {
            lua_pop(L, 1);
            lua_rawgeti(L, 1, 1);
        }
        r = lua_isnumber(L, -1) ? (int)lua_tointeger(L, -1) : 0;
        lua_pop(L, 1);

        /* Green */
        lua_getfield(L, 1, "g");
        if (lua_isnil(L, -1))
        {
            lua_pop(L, 1);
            lua_rawgeti(L, 1, 2);
        }
        g = lua_isnumber(L, -1) ? (int)lua_tointeger(L, -1) : 0;
        lua_pop(L, 1);

        /* Blue */
        lua_getfield(L, 1, "b");
        if (lua_isnil(L, -1))
        {
            lua_pop(L, 1);
            lua_rawgeti(L, 1, 3);
        }
        b = lua_isnumber(L, -1) ? (int)lua_tointeger(L, -1) : 0;
        lua_pop(L, 1);

        valid = 1;
    }

    if (pushed_fb)
        lua_pop(L, 1);

    if (!valid)
    {
        lua_pushnil(L);
        return 1;
    }

    char buf[ANSI_BUF];
    size_t n = build_ansi(buf, fb, r, g, b);
    lua_pushlstring(L, buf, n);
    return 1;
}

ALWAYS_INT l_colorFromHsv(STATE) {
    const char *fb = "38";

    int h = (int)luaL_checkinteger(L, 1);
    int s = (int)luaL_checkinteger(L, 2);
    int v = (int)luaL_checkinteger(L, 3);
    fb = luaL_optstring(L, 4, fb);

    int h_deg = h % 360;
    float s_norm = (float)s / 100;
    float v_norm = (float)v / 100;

    float c = v_norm * s_norm;
    int x = c * (1 - abs((h_deg / 60) % 2 - 1));
    float m = v_norm - c;

    float r1, g1, b1;

    if (h_deg < 60 ) {
        r1 = c;
        g1 = x;
        b1 = 0.0f;
    }else if (h_deg < 120) {
        r1 = x;
        g1 = c;
        b1 = 0.0f;
    }else if (h_deg < 180) {
        r1 = 0.0f;
        g1 = c;
        b1 = x;
    }else if (h_deg < 240) {
        r1 = 0.0f;
        g1 = x;
        b1 = c;
    }else if (h_deg < 300) {
        r1 = x;
        g1 = 0.0f;
        b1 = c;
    }else {
        r1 = c;
        g1 = 0.0f;
        b1 = x;
    }

    int r,g,b;

    r = (int)fmax(0, fmin(255, floor((r1 + m) * 255 + 0.5)));
    g = (int)fmax(0, fmin(255, floor((g1 + m) * 255 + 0.5)));
    b = (int)fmax(0, fmin(255, floor((b1 + m) * 255 + 0.5)));

    lua_pushfstring(L, "#%02x%02x%02x", r, g, b);
    lua_pushstring(L, fb);

    return l_colorFromHex(L);
}

int luaopen_rmp_colors(lua_State *L) {
    static const luaL_Reg lib[] = {
        {"colorFromHex", l_colorFromHex},
        {"colorFromHsv", l_colorFromHsv},
        {NULL, NULL}
    };
    luaL_newlib(L, lib);
    return 1;
}

#endif // _COLORS_C

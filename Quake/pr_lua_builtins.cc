/*
Copyright (C) 2026 Noel Cower

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/

#include "quakedef.h"
#include "q_ctype.h"

#include <lua.h>
#include <lualib.h>

byte *PR_LoadLuaCode (const char *filename, qboolean fatal, size_t *compiled_size); // pr_lua.cc

static int Lua_Print (lua_State *L);
static int Lua_RequireScript (lua_State *L);
static void Lua_CreateRequire (lua_State *L);

void Lua_SetRequireCache (lua_State *L, const char *name);

void Lua_RegisterBuiltIns (lua_State *L)
{
  // print(...)
	lua_pushcclosure(L, Lua_Print, "print", 0);
	lua_setglobal(L, "print");
	// require(...)
  Lua_CreateRequire (L);
}

static int Lua_Print (lua_State *L)
{
	const char *str;
	size_t      len;
	lua_concat(L, lua_gettop(L));
	str = lua_tolstring(L, -1, &len);
	if (!str)
		return 0;
	Con_SafePrintf((len > 0 && str[len - 1] == '\n') ? "%s" : "%s\n", str);
	return 0;
}

static void Lua_CreateRequire (lua_State *L)
{
	int top = lua_gettop(L);
	lua_newtable(L);
	lua_pushcclosure(L, Lua_RequireScript, "require", 1);
	lua_setglobal(L, "require");
	lua_settop(L, top);
}

static qboolean Lua_CheckModulePath (const char *path, size_t len)
{
	if (!path || len == 0 || !path[0] || path[0] == '/' || path[0] == '.')
		return false;
	for (; len && path[0]; ++path, --len)
	{
		if (path[0] == '\\' || path[0] == '*' || path[0] == '?')
			return false; // Don't accept '\' or wildcard-y chars
		if (len > 2 && path[0] == '/' && (path[1] == '/' || path[1] == '.'))
			return false; // Don't accept / or . at the start of any segment.
	}
	return true;
}

static int Lua_RequireScript (lua_State *L)
{
	const char *required_name;
	size_t      required_name_len;
	char        required_path[MAX_QPATH];
	byte       *lua_code;
	size_t      lua_code_size;

	if (!lua_isstring(L, 1))
		luaL_typeerror(L, 1, "string");
	required_name = lua_tolstring(L, 1, &required_name_len);
	if (required_name_len >= MAX_QPATH)
		luaL_argerror(L, 1, "required path is too long");
	if (!Lua_CheckModulePath(required_name, required_name_len))
		luaL_argerror(L, 1, "require only accepts simple paths");

	COM_StripExtension(required_name, required_path, MAX_QPATH);
	Con_Printf("Attempting to load module for %s\n", required_name);

	lua_rawgetfield(L, lua_upvalueindex(1), required_path);
	if (!lua_isnoneornil(L, -1))
	{
		Con_Printf("Module %s found in cache, not reloading\n", required_name);
		if (lua_istable(L, -1) || lua_isfunction(L, -1))
			return 1; // Being lazy, but only return a table/fn if it's returned by the module.
		return 0;
	}
	lua_pop(L, 1);

	if (lua_getreadonly(L, lua_upvalueindex(1)))
	{
		lua_pushstring(L, "require not permitted after initial load");
		lua_error(L);
		return 0;
	}

	Con_Printf("Module %s not found in cache\n", required_name);
	lua_code = PR_LoadLuaCode(required_name, false, &lua_code_size);
	if (!lua_code)
	{
		lua_pushfstring(L, "require(%s): module not found", required_path);
		lua_error(L);
		return 0;
	}

	luau_load(L, required_path, (const char *) lua_code, lua_code_size, 0);
	free(lua_code);
	lua_code = NULL;

	// Store loaded function in require table.
	Con_Printf("Running module %s\n", required_name);
	lua_call(L, 0, 1); // Let it go through lua_error.

	lua_pushvalue(L, -1);
	Lua_SetRequireCache(L, required_path);

	Con_Printf("Ran module %s\n", required_name);

	return 1;
}

void Lua_LockRequire (lua_State *L)
{
	int top = lua_gettop(L);

	lua_getglobal(L, "require");
	lua_getupvalue(L, -1, 1);
	lua_setreadonly(L, -1, true);

	lua_settop(L, top);
}

void Lua_SetRequireCache (lua_State *L, const char *name)
{
	int  i;
	char cache_path[MAX_QPATH];

	// Strip extension (for bytecode vs source) and lowercase to normalize.
	q_strlcat(cache_path, name, MAX_QPATH);
	COM_StripExtension(cache_path, cache_path, MAX_QPATH);
	for (i = 0; i < MAX_QPATH && cache_path[i] != '\0'; ++i)
		cache_path[i] = (char) q_tolower(cache_path[i]);

	if (lua_istable(L, -1))
		lua_setreadonly(L, -1, true);
	else if (!lua_isfunction(L, -1))
	{
		lua_pop(L, 1);
		lua_pushboolean(L, true);
	}
	lua_getglobal(L, "require");
	lua_getupvalue(L, -1, 1);
	lua_insert(L, -3);
	lua_pop(L, 1);
	lua_rawsetfield(L, -2, name);
	lua_pop(L, 1);
}

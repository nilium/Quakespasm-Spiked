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

#include <lua.h>
#include <luacode.h>
#include <lualib.h>

void Lua_LockRequire (lua_State *L); // pr_lua_builtins.cc

static lua_CompileOptions lua_compile_options = {
    .optimizationLevel = 1,
    .debugLevel        = 1,
    .typeInfoLevel     = 0,
    .coverageLevel     = 0,

    // alternative global builtin to construct vectors, in addition to default builtin 'vector.create'
    .vectorLib = nullptr,
    .vectorCtor = nullptr,

    // alternative vector type name for type tables, in addition to default type 'vector'
    .vectorType = nullptr,

    // 0 - 32-bit float vector components
    // 1 - 64-bit double vector components
    .vectorPrecision = 1,

    // null-terminated array of globals that are mutable; disables the import optimization for fields accessed through these
    .mutableGlobals = nullptr,

    // null-terminated array of userdata types that will be included in the type information
    .userdataTypes = nullptr,

    // null-terminated array of globals which act as libraries and have members with known type and/or constant value
    // when an import of one of these libraries is accessed, callbacks below will be called to receive that information
    .librariesWithKnownMembers = nullptr,
    .libraryMemberTypeCb = nullptr,
    .libraryMemberConstantCb = nullptr,

    // null-terminated array of library functions that should not be compiled into a built-in fastcall ("name" "lib.name")
    .disabledBuiltins = nullptr,
};

// Loads a Lua source file, either script (in which case it compiles it) or bytecode.
// The returned pointer must be freed by the caller if not NULL.
// NULL is returned only on failure (file doesn't exist, invalid path, etc.).
byte *PR_LoadLuaCode (const char *filename, qboolean fatal, size_t *compiled_size)
{
	char  *temp;
	char  *lua_source;
	int    name_len;
	int    source_len;
	size_t lua_compiled_size;
	char   lua_filename[MAX_QPATH];

	if (!compiled_size)
	{
		// Cannot reasonably use compiled code without knowing the size, so fatal error.
		Host_Error("compiled_size == NULL: cannot use compiled script for %s", filename);
		return NULL;
	}

	COM_StripExtension(filename, lua_filename, MAX_QPATH);
	name_len = Q_strlen(lua_filename);
	if (MAX_QPATH - name_len < 6)
	{
		// This is more of a "this cannot possibly work" error and is necessarily fatal.
		Host_Error("cannot load %s Lua variants: paths exceed MAX_QPATH (%d)", filename, (int) MAX_QPATH); // noreturn
		return NULL;
	}

	q_strlcat(lua_filename, ".lua", MAX_QPATH);
	lua_source = (char *) COM_LoadMallocFileSized(lua_filename, &source_len, NULL);
	if (lua_source) // Compile source to bytecode if found
	{
		temp = luau_compile((const char *) lua_source, Q_strlen((const char *) lua_source), &lua_compile_options, &lua_compiled_size);
		free(lua_source);
		lua_source = temp;
		temp       = NULL;

		if (!lua_source && fatal)
		{
			Host_Error("Failed to compile Lua script %s for %s", lua_filename, filename); // noreturn
			return NULL;
		}
		else if (!lua_source)
		{
			Con_Printf("Failed to compile Lua script %s for %s", lua_filename, filename);
			return NULL; // non-fatal, just don't load anything.
		}
	}
	else // Try to load bytecode
	{
		q_strlcat(lua_filename, "c", MAX_QPATH);
		lua_source = (char *) COM_LoadMallocFileSized(lua_filename, &source_len, NULL);
		if (lua_source)
			lua_compiled_size = (size_t) source_len;
	}

	if (!lua_source && fatal)
	{
		Host_Error("Lua script for %s not found", filename); // noreturn
		return NULL;
	}
	else if (!lua_source)
	{
		Con_Printf("Lua script for %s not found\n", filename);
		return NULL; // non-fatal, just don't load anything.
	}

	*compiled_size = lua_compiled_size;

	return (byte *) lua_source;
}

void Lua_RegisterBuiltIns (lua_State *L);
void Lua_SetRequireCache (lua_State *L, const char *name);
qboolean PR_LoadLuaProgs (const char *filename, qboolean fatal)
{
	byte       *lua_code;
	size_t      lua_code_size;
	const char *lua_err;
	char        source_name[MAX_QPATH];
	int         call_status;
	lua_State  *L = qcvm->luauvm;

	qcvm->luauvm = NULL;
	if (L)
		lua_close(L);

	// TODO(ncower): compute CRC of loaded scripts? no intent to use with multiplayer, but eh.
	lua_code = PR_LoadLuaCode(filename, fatal, &lua_code_size);
	if (!lua_code)
		return false;

	L = luaL_newstate();
	luaL_openlibs(L);

	Lua_RegisterBuiltIns (L);

	// // Replace _G so scripts can define their own globals while keeping the root global table
	// // read-only.
	// lua_newtable (L); // _G wrapper
	// lua_newtable (L); // _G metatable
	// lua_pushvalue (L, LUA_GLOBALSINDEX); // Get the root global table.
	// lua_rawsetfield (L, -2, "__index"); // Set metatable __index to root global table.
	// lua_setreadonly(L, -1, true); // Set _G metatable to readonly.
	// lua_setmetatable(L, -2); // Set the _G wrapper's metatable.
	// lua_setglobal (L, "_G"); // Set _G to the wrapper metatable.

	luau_load(L, filename, (const char *) lua_code, lua_code_size, 0);
	free(lua_code);
	lua_code = NULL;

	// Treat root program as loaded. NB: originally this stored the loaded function, but that
	// wasn't great. This code still comes later to make sure the load happens and then the code
	// is immediately freed afterward.
	COM_StripExtension(filename, source_name, MAX_QPATH);
	lua_pushboolean(L, true);
	Lua_SetRequireCache(L, source_name);

	call_status = lua_pcall(L, 0, 0, 0);
	if (call_status != LUA_OK)
	{
		lua_err = lua_tolstring(L, -1, NULL);
		if (!lua_err)
			lua_err = "unknown error";
		Con_Printf("failed loading Lua script for %s: %s\n", filename, lua_err);
		lua_close(L);
		if (fatal)
			Host_Error("fatal error loading Lua script for %s", filename);
		return false;
	}

	// Lock require to prevent further script loading but keep the loaded caches for reuse.
	Lua_LockRequire(L);

	// With the main script loaded, make globals readonly.
	luaL_sandbox(L);

	qcvm->luauvm = L;
	Con_Printf("Loaded Lua script for %s\n", filename);

	return true;
}

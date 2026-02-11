#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

lua_State *L;

internal i32 l_GetPosition(lua_State *L) {
  Entity *e = (Entity *)lua_touserdata(L, 1);

  if (e) {
    lua_pushnumber(L, e->position[0]);
    lua_pushnumber(L, e->position[1]);
    lua_pushnumber(L, e->position[2]);
    return 3;
  }
  return 0;
}

internal i32 l_IsKeyDown(lua_State *L) {
  i32 key = (i32)lua_tointeger(L, 1);

  if (key >= 0 && key < MENG_KEY_COUNT) {
    lua_pushboolean(L, newInput[key].is_down);
  } else {
    lua_pushboolean(L, 0);
  }

  return 1;
}

internal i32 l_CheckCollision(lua_State *L) {
  Entity *me = (Entity *)lua_touserdata(L, 1);

  if (!me) {
    lua_pushboolean(L, 0);
    return 1;
  }

  for (u32 i = 0; i < globalScene.entity_count; ++i) {
    Entity *other = &globalScene.entities[i];

    if (me == other)
      continue;

    if (physics_check_aabb(me->world_aabb, other->world_aabb)) {
      lua_pushboolean(L, 1);

      lua_pushlightuserdata(L, other);
      return 2;
    }
  }

  lua_pushboolean(L, 0);
  return 1;
}

int l_ResolveCollision(lua_State *L) {
  Entity *a = (Entity *)lua_touserdata(L, 1);
  Entity *b = (Entity *)lua_touserdata(L, 2);

  if (a && b) {
    if (a->is_static) return 0;
    if (b->is_trigger) return 0;

    vec3 push;
    physics_get_penetration(push, a->world_aabb, b->world_aabb);

    glm_vec3_add(a->position, push, a->position);

    _entity_update_matrix(a);
  }
  return 0;
}

internal void register_lua_keys(lua_State *L) {
  lua_newtable(L);

  const char *key_names[] = {"Space",
                             "Apostrophe",
                             "Comma",
                             "Minus",
                             "Period",
                             "Slash",
                             "K0",
                             "K1",
                             "K2",
                             "K3",
                             "K4",
                             "K5",
                             "K6",
                             "K7",
                             "K8",
                             "K9",
                             "Semicolon",
                             "Equal",
                             "A",
                             "B",
                             "C",
                             "D",
                             "E",
                             "F",
                             "G",
                             "H",
                             "I",
                             "J",
                             "K",
                             "L",
                             "M",
                             "N",
                             "O",
                             "P",
                             "Q",
                             "R",
                             "S",
                             "T",
                             "U",
                             "V",
                             "W",
                             "X",
                             "Y",
                             "Z",
                             "LeftBracket",
                             "Backslash",
                             "RightBracket",
                             "GraveAccent",
                             "World1",
                             "World2",
                             "Escape",
                             "Enter",
                             "Tab",
                             "Backspace",
                             "Insert",
                             "Delete",
                             "Right",
                             "Left",
                             "Down",
                             "Up",
                             "PageUp",
                             "PageDown",
                             "Home",
                             "End",
                             "CapsLock",
                             "ScrollLock",
                             "NumLock",
                             "PrintScreen",
                             "Pause",
                             "F1",
                             "F2",
                             "F3",
                             "F4",
                             "F5",
                             "F6",
                             "F7",
                             "F8",
                             "F9",
                             "F10",
                             "F11",
                             "F12",
                             "F13",
                             "F14",
                             "F15",
                             "F16",
                             "F17",
                             "F18",
                             "F19",
                             "F20",
                             "F21",
                             "F22",
                             "F23",
                             "F24",
                             "F25",
                             "KP0",
                             "KP1",
                             "KP2",
                             "KP3",
                             "KP4",
                             "KP5",
                             "KP6",
                             "KP7",
                             "KP8",
                             "KP9",
                             "KPDecimal",
                             "KPDivide",
                             "KPMultiply",
                             "KPSubtract",
                             "KPAdd",
                             "KPEnter",
                             "KPEqual",
                             "LeftShift",
                             "LeftControl",
                             "LeftAlt",
                             "LeftSuper",
                             "RightShift",
                             "RightControl",
                             "RightAlt",
                             "RightSuper",
                             "Menu"};

  for (int i = 0; i < MENG_KEY_COUNT; ++i) {
    lua_pushinteger(L, i);
    lua_setfield(L, -2, key_names[i]);
  }

  lua_setglobal(L, "Key");
}

// Lua: api.translate(entity, x, y, z)
int l_EntityTranslate(lua_State *L) {
  Entity *e = (Entity *)lua_touserdata(L, 1);
  f32 x     = (f32)lua_tonumber(L, 2);
  f32 y     = (f32)lua_tonumber(L, 3);
  f32 z     = (f32)lua_tonumber(L, 4);

  if (e) {
    entity_translate(e, (vec3){x, y, z});
  }
  return 0;
}

// Lua: api.rotate(entity, x, y, z)
// Note: These are deltas (change in rotation), not absolute values.
int l_EntityRotate(lua_State *L) {
  Entity *e = (Entity *)lua_touserdata(L, 1);
  f32 x     = (f32)lua_tonumber(L, 2);
  f32 y     = (f32)lua_tonumber(L, 3);
  f32 z     = (f32)lua_tonumber(L, 4);

  if (e) {
    entity_rotate(e, (vec3){x, y, z});
  }
  return 0;
}

// Lua: api.scale(entity, x, y, z)
int l_EntityScale(lua_State *L) {
  Entity *e = (Entity *)lua_touserdata(L, 1);
  f32 x     = (f32)lua_tonumber(L, 2);
  f32 y     = (f32)lua_tonumber(L, 3);
  f32 z     = (f32)lua_tonumber(L, 4);

  if (e) {
    entity_scale(e, (vec3){x, y, z});
  }
  return 0;
}

int l_EntitySetScale(lua_State *L) {
  Entity *e = (Entity *)lua_touserdata(L, 1);
  f32 x     = (f32)lua_tonumber(L, 2);
  f32 y     = (f32)lua_tonumber(L, 3);
  f32 z     = (f32)lua_tonumber(L, 4);

  if (e) {
    vec3 scale = {x, y, z};
    entity_set_scale(e, scale);
  }
  return 0;
}

void script_init(void) {
  L = luaL_newstate();
  luaL_openlibs(L);

  lua_newtable(L);

  lua_pushcfunction(L, l_GetPosition);
  lua_setfield(L, -2, "get_position");

  lua_pushcfunction(L, l_IsKeyDown);
  lua_setfield(L, -2, "is_key_down");

  lua_pushcfunction(L, l_EntityTranslate);
  lua_setfield(L, -2, "translate");

  lua_pushcfunction(L, l_EntityRotate);
  lua_setfield(L, -2, "rotate");

  lua_pushcfunction(L, l_EntityScale);
  lua_setfield(L, -2, "scale");

  lua_pushcfunction(L, l_CheckCollision);
  lua_setfield(L, -2, "check_collision");

  lua_pushcfunction(L, l_ResolveCollision);
  lua_setfield(L, -2, "resolve_collision");

  lua_pushcfunction(L, l_EntitySetScale);
  lua_setfield(L, -2, "set_scale");

  lua_setglobal(L, "api");
  register_lua_keys(L);
}

void script_cleanup(void) {
  if (L)
    lua_close(L);
}

void entity_attach_script(Entity *entity, const char *filepath) {
  if (!filepath || filepath[0] == '\0') {
    entity->script_ref = LUA_NOREF;
    return;
  }

  if (luaL_loadfile(L, filepath) != LUA_OK) {
    printf("Lua Error (Load): %s\n", lua_tostring(L, -1));
    lua_pop(L, 1);
    return;
  }

  if (lua_pcall(L, 0, 1, 0) != LUA_OK) {
    printf("Lua Error (Run): %s\n", lua_tostring(L, -1));
    lua_pop(L, 1);
    return;
  }

  entity->script_ref = luaL_ref(L, LUA_REGISTRYINDEX);
}

void script_update_entity(Entity *entity, f32 dt) {
  if (entity->script_ref == LUA_NOREF)
    return;

  lua_rawgeti(L, LUA_REGISTRYINDEX, entity->script_ref);

  lua_getfield(L, -1, "update");

  lua_pushlightuserdata(L, entity);
  lua_pushnumber(L, dt);

  if (lua_pcall(L, 2, 0, 0) != LUA_OK) {
    printf("Lua Error (Update): %s\n", lua_tostring(L, -1));
    lua_pop(L, 1);
  }

  lua_pop(L, 1);
}

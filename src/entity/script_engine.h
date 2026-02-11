#ifndef MENG_SCRIPT_ENGINE_H
#define MENG_SCRIPT_ENGINE_H

#include "entity.h" // Needed for Entity*

void script_init(void);
void script_cleanup(void);
void entity_attach_script(Entity *entity, const char *filepath);
void script_update_entity(Entity *entity, f32 dt);

#endif

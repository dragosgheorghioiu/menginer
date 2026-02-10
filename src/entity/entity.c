#include "entity.h"

inline internal void _get_local_matrix(Entity *entity, mat4 dest) {
    glm_mat4_identity(dest);
    
    glm_translate(dest, entity->position);
    
    glm_rotate(dest, glm_rad(entity->rotation[0]), (vec3){1.0f, 0.0f, 0.0f});
    glm_rotate(dest, glm_rad(entity->rotation[1]), (vec3){0.0f, 1.0f, 0.0f});
    glm_rotate(dest, glm_rad(entity->rotation[2]), (vec3){0.0f, 0.0f, 1.0f});
    
    glm_scale(dest, entity->scale);
}

inline internal void _entity_update_matrix(Entity *entity) {
    mat4 local_matrix;
    _get_local_matrix(entity, local_matrix);

    if (entity->parent) {
        glm_mat4_mul(entity->parent->model, local_matrix, entity->model);
    } else {
        glm_mat4_copy(local_matrix, entity->model);
    }

    mat3 n_mat3;
    glm_mat4_pick3(entity->model, n_mat3);
    glm_mat3_inv(n_mat3, n_mat3);
    glm_mat3_transpose(n_mat3);
    glm_mat4_identity(entity->normal);
    glm_mat4_ins3(n_mat3, entity->normal);

    Entity *child = entity->first_child;
    while (child != NULL) {
        _entity_update_matrix(child);
        child = child->next_sibling;
    }
}

internal void entity_init(Entity *entity, vec3 position, vec3 rotation, vec3 scale) {
    glm_vec3_copy(position, entity->position);
    glm_vec3_copy(rotation, entity->rotation);
    glm_vec3_copy(scale, entity->scale);

    // Initialize pointers to NULL
    entity->parent = NULL;
    entity->first_child = NULL;
    entity->next_sibling = NULL;

    _entity_update_matrix(entity);
}

// --- Hierarchy API Implementation ---

internal void entity_remove_parent(Entity *child) {
    if (!child->parent) return;

    Entity *parent = child->parent;
    Entity *prev = NULL;
    Entity *curr = parent->first_child;

    // Remove child from parent's linked list
    while (curr != NULL) {
        if (curr == child) {
            if (prev) {
                prev->next_sibling = child->next_sibling;
            } else {
                parent->first_child = child->next_sibling;
            }
            break;
        }
        prev = curr;
        curr = curr->next_sibling;
    }

    child->parent = NULL;
    child->next_sibling = NULL;
    
    // Update child (it is now root, so World = Local)
    _entity_update_matrix(child);
}

internal void entity_add_child(Entity *parent, Entity *child) {
    if (child->parent == parent) return; // Already attached
    if (child == parent) return; // Prevent self-parenting loop

    // 1. Detach from old parent if it has one
    if (child->parent) {
        entity_remove_parent(child);
    }

    // 2. Link to new parent
    child->parent = parent;
    child->next_sibling = parent->first_child; // Insert at head
    parent->first_child = child;

    // 3. Update the child's world matrix to reflect the new parent
    // Note: This implementation keeps Local Transform constant, 
    // so the child will visually "jump" to the parent's location + offset.
    _entity_update_matrix(child); 
}

internal void entity_update_global(Entity *entity) {
    _entity_update_matrix(entity);
}

// --- Transform Setters ---

internal void entity_translate(Entity *entity, vec3 velocity) {
    glm_vec3_add(entity->position, velocity, entity->position);
    _entity_update_matrix(entity);
}

internal void entity_rotate(Entity *entity, vec3 delta_rotation) {
    glm_vec3_add(entity->rotation, delta_rotation, entity->rotation);

    // Normalize angles 0-360
    for (int i = 0; i < 3; i++) {
        if (entity->rotation[i] > 360.0f) entity->rotation[i] -= 360.0f;
        if (entity->rotation[i] < 0.0f)   entity->rotation[i] += 360.0f;
    }

    _entity_update_matrix(entity);
}

internal void entity_scale(Entity *entity, vec3 scale_factor) {
    glm_vec3_mul(entity->scale, scale_factor, entity->scale);
    _entity_update_matrix(entity);
}

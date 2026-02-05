#ifndef MENG_CAMERA_
#define MENG_CAMERA_

#include "../../third_party/cglm/include/cglm/cglm.h"
#include "../../utils/platform.h"

enum CameraProjectionType { PERSPECTIVE, ORTHOGRAPHIC };

typedef struct Camera Camera;
struct Camera {
  enum CameraProjectionType type;
  mat4 projection_matrix;
  mat4 view_matrix;
};

// projection matrix
internal void camera_set_ortho_proj(Camera *camera, f32 left, f32 right,
                                    f32 top, f32 bottom, f32 near_plane,
                                    f32 far_plane);
internal void camera_set_persp_proj(Camera *camera, f32 fovy, f32 aspect,
                                    f32 near_plane, f32 far_plane);

// view matrix
internal void camera_set_view_direction(Camera *camera, vec3 position,
                                        vec3 direction, vec3 up);
internal void camera_set_view_target(Camera *camera, vec3 position, vec3 target,
                                     vec3 up);

void camera_rotate(Camera *camera, float yaw, float pitch, float roll);
void camera_rotate_fps(Camera *camera, float yaw, float pitch);
void camera_rotate_world(Camera *camera, float yaw, float pitch, float roll);

global_variable Camera globalCamera;

#endif // MENG_CAMERA_

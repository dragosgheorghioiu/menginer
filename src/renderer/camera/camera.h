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
void camera_set_ortho_proj(Camera *camera, f32 left, f32 right, f32 top,
                           f32 bottom, f32 near_plane, f32 far_plane);
void camera_set_persp_proj(Camera *camera, f32 fovy, f32 aspect, f32 near_plane,
                           f32 far_plane);

// view matrix
void camera_set_view_direction(Camera *camera, vec3 position, vec3 direction,
                               vec3 up);
void camera_set_view_target(Camera *camera, vec3 position, vec3 target,
                            vec3 up);

global_variable Camera globalCamera;
#endif // MENG_CAMERA_

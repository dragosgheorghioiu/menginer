#ifndef MENG_CAMERA_
#define MENG_CAMERA_

#include "../../renderer/vertex/vertex.h"
#include "../../third_party/cglm/include/cglm/cglm.h"
#include "../../utils/platform.h"

enum CameraProjectionType { PERSPECTIVE, ORTHOGRAPHIC };

typedef struct Camera Camera;
struct Camera {
  enum CameraProjectionType type;
  mat4 projection_matrix;
  mat4 view_matrix;
  mat4 view_proj;

  vec3 position;
  vec3 front;
  vec3 up;
  vec3 right;
  vec3 world_up;

  f32 yaw;
  f32 pitch;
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

inline internal void camera_update_vectors(Camera *camera);
internal void camera_move_fps(Camera *camera, vec3 direction, f32 speed);
internal void camera_look_fps(Camera *camera, f32 x_offset, f32 y_offset);
internal void camera_rotate_fps(Camera *camera, f32 x_offset, f32 y_offset,
                                f32 sensitivity);
internal void camera_init(Camera *camera, enum CameraProjectionType type,
                          f32 aspect);

internal Frustum camera_extract_frustum(Camera *camera);
inline internal void _camera_update_view_proj(Camera *camera);

global_variable Camera globalCamera;

#endif // MENG_CAMERA_

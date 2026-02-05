#include "camera.h"

#include <math.h>

void camera_set_ortho_proj(Camera *camera, f32 left, f32 right, f32 top,
                           f32 bottom, f32 near_plane, f32 far_plane) {
  glm_mat4_identity(camera->projection_matrix);
  camera->projection_matrix[0][0] = 2.0f / (right - left);
  camera->projection_matrix[1][1] = 2.0f / (bottom - top);
  camera->projection_matrix[2][2] = 1.0f / (far_plane - near_plane);
  camera->projection_matrix[3][0] = -(right + left) / (right - left);
  camera->projection_matrix[3][1] = -(bottom + top) / (bottom - top);
  camera->projection_matrix[3][2] = -near_plane / (far_plane - near_plane);

  camera->type = ORTHOGRAPHIC;
}

void camera_set_persp_proj(Camera *camera, f32 fovy, f32 aspect, f32 near_plane,
                           f32 far_plane) {
  f32 tan_half_fovy = tan(fovy / 2.0f);

  glm_mat4_zero(camera->projection_matrix);

  camera->projection_matrix[0][0] = 1.0f / (aspect * tan_half_fovy);
  camera->projection_matrix[1][1] = 1.0f / (tan_half_fovy);
  camera->projection_matrix[2][2] = far_plane / (far_plane - near_plane);
  camera->projection_matrix[2][3] = 1.0f;
  camera->projection_matrix[3][2] = -(far_plane * near_plane) / (far_plane - near_plane);

  camera->type = PERSPECTIVE;
}

void camera_set_view_direction(Camera *camera, vec3 position, vec3 direction,
                               vec3 up) {
  vec3 w, u, v;

  glm_vec3_normalize_to(direction, w);

  glm_vec3_cross(w, up, u);
  glm_vec3_normalize(u);

  glm_vec3_cross(w, u, v);

  glm_mat4_identity(camera->view_matrix);
  camera->view_matrix[0][0] = u[0];
  camera->view_matrix[1][0] = u[1];
  camera->view_matrix[2][0] = u[2];
  camera->view_matrix[0][1] = v[0];
  camera->view_matrix[1][1] = v[1];
  camera->view_matrix[2][1] = v[2];
  camera->view_matrix[0][2] = w[0];
  camera->view_matrix[1][2] = w[1];
  camera->view_matrix[2][2] = w[2];

  camera->view_matrix[3][0] = -glm_vec3_dot(u, position);
  camera->view_matrix[3][1] = -glm_vec3_dot(v, position);
  camera->view_matrix[3][2] = -glm_vec3_dot(w, position);
}

void camera_set_view_target(Camera *camera, vec3 position, vec3 target,
                            vec3 up) {
  vec3 look_at;
  glm_vec3_sub(target, position, look_at);

  camera_set_view_direction(camera, position, look_at, up);
}

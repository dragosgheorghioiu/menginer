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
  camera->projection_matrix[1][1] = -1.0f / (tan_half_fovy);
  camera->projection_matrix[2][2] = far_plane / (far_plane - near_plane);
  camera->projection_matrix[2][3] = 1.0f;
  camera->projection_matrix[3][2] =
      -(far_plane * near_plane) / (far_plane - near_plane);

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

void camera_rotate(Camera *camera, float yaw, float pitch, float roll) {
  mat4 transform;
  glm_mat4_inv(camera->view_matrix, transform);

  vec3 right, up, forward;
  glm_vec3_copy(transform[0], right);
  glm_vec3_copy(transform[1], up);
  vec3 neg_forward = {-transform[2][0], -transform[2][1], -transform[2][2]};
  glm_vec3_copy(neg_forward, forward);

  mat4 rotation = GLM_MAT4_IDENTITY_INIT;

  if (fabsf(yaw) > 0.0001f) {
    glm_rotate(rotation, yaw, up);
  }

  if (fabsf(pitch) > 0.0001f) {
    glm_rotate(rotation, pitch, right);
  }

  if (fabsf(roll) > 0.0001f) {
    glm_rotate(rotation, roll, forward);
  }

  glm_mat4_mul(rotation, transform, transform);

  glm_mat4_inv(transform, camera->view_matrix);
}

void camera_rotate_fps(Camera *camera, float yaw, float pitch) {
  mat4 transform;
  glm_mat4_inv(camera->view_matrix, transform);

  vec3 world_up = {0.0f, 1.0f, 0.0f};

  vec3 right;
  glm_vec3_copy(transform[0], right);

  mat4 rotation = GLM_MAT4_IDENTITY_INIT;

  if (fabsf(yaw) > 0.0001f) {
    glm_rotate(rotation, yaw, world_up);
  }

  if (fabsf(pitch) > 0.0001f) {
    glm_rotate(rotation, pitch, right);
  }

  glm_mat4_mul(rotation, transform, transform);

  glm_mat4_inv(transform, camera->view_matrix);
}

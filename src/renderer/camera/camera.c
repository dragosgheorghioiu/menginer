#include "camera.h"

#include <math.h>

internal void camera_set_ortho_proj(Camera *camera, f32 left, f32 right,
                                    f32 top, f32 bottom, f32 near_plane,
                                    f32 far_plane) {
  glm_mat4_identity(camera->projection_matrix);
  camera->projection_matrix[0][0] = 2.0f / (right - left);
  camera->projection_matrix[1][1] = 2.0f / (bottom - top);
  camera->projection_matrix[2][2] = 1.0f / (far_plane - near_plane);
  camera->projection_matrix[3][0] = -(right + left) / (right - left);
  camera->projection_matrix[3][1] = -(bottom + top) / (bottom - top);
  camera->projection_matrix[3][2] = -near_plane / (far_plane - near_plane);

  camera->type = ORTHOGRAPHIC;
}

internal void camera_set_persp_proj(Camera *camera, f32 fovy, f32 aspect,
                                    f32 near_plane, f32 far_plane) {
  f32 tan_half_fovy = tan(fovy / 2.0f);

  glm_mat4_zero(camera->projection_matrix);

  camera->projection_matrix[0][0] = 1.0f / (aspect * tan_half_fovy);
  camera->projection_matrix[1][1] = -1.0f / (tan_half_fovy);
  camera->projection_matrix[2][2] = far_plane / (far_plane - near_plane);
  camera->projection_matrix[2][3] = 1.0f;
  camera->projection_matrix[3][2] =
      -(far_plane * near_plane) / (far_plane - near_plane);

  camera->type = PERSPECTIVE;
  _camera_update_view_proj(camera);
}

internal void camera_set_view_direction(Camera *camera, vec3 position,
                                        vec3 direction, vec3 up) {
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

internal void camera_set_view_target(Camera *camera, vec3 position, vec3 target,
                                     vec3 up) {
  vec3 look_at;
  glm_vec3_sub(target, position, look_at);

  camera_set_view_direction(camera, position, look_at, up);
}

inline internal void camera_update_vectors(Camera *camera) {
  vec3 front;
  front[0] = cosf(glm_rad(camera->yaw)) * cosf(glm_rad(camera->pitch));
  front[1] = sinf(glm_rad(camera->pitch));
  front[2] = sinf(glm_rad(camera->yaw)) * cosf(glm_rad(camera->pitch));
  glm_vec3_normalize_to(front, camera->front);

  glm_vec3_cross(camera->front, camera->world_up, camera->right);
  glm_vec3_normalize(camera->right);

  glm_vec3_cross(camera->right, camera->front, camera->up);
  glm_vec3_normalize(camera->up);

  vec3 target;
  glm_vec3_add(camera->position, camera->front, target);
  glm_lookat(camera->position, target, camera->up, camera->view_matrix);

  _camera_update_view_proj(camera);
}

internal void camera_move_fps(Camera *camera, vec3 direction, f32 speed) {
  vec3 flat_front = {camera->front[0], 0.0f, camera->front[2]};
  glm_vec3_normalize(flat_front);

  vec3 move;

  glm_vec3_scale(flat_front, direction[2] * speed, move);
  glm_vec3_add(camera->position, move, camera->position);

  glm_vec3_scale(camera->right, direction[0] * speed, move);
  glm_vec3_add(camera->position, move, camera->position);

  glm_vec3_scale(camera->world_up, direction[1] * speed, move);
  glm_vec3_add(camera->position, move, camera->position);

  camera_update_vectors(camera);
}

internal void camera_look_fps(Camera *camera, f32 x_offset, f32 y_offset) {
  camera->yaw += x_offset;
  camera->pitch += y_offset;

  if (camera->pitch > 89.0f)
    camera->pitch = 89.0f;
  if (camera->pitch < -89.0f)
    camera->pitch = -89.0f;

  camera_update_vectors(camera);
}

internal void camera_rotate_fps(Camera *camera, f32 x_offset, f32 y_offset,
                                f32 sensitivity) {
  x_offset *= sensitivity;
  y_offset *= sensitivity;

  camera->yaw += x_offset;
  camera->pitch += y_offset;

  if (camera->pitch > 89.0f)
    camera->pitch = 89.0f;
  if (camera->pitch < -89.0f)
    camera->pitch = -89.0f;

  camera_update_vectors(camera);
}

internal void camera_init(Camera *camera, enum CameraProjectionType type,
                          f32 aspect) {
  camera->type = type;
  switch (type) {
  case PERSPECTIVE: {
    camera_set_persp_proj(&globalCamera, glm_rad(50.0f), aspect, 0.1f, 10.0f);
  } break;
  case ORTHOGRAPHIC: {
    camera_set_ortho_proj(&globalCamera, -aspect, aspect, -1.0f, 1.0f, -1.0f,
                          1.0f);
  } break;
  }

  glm_vec3_zero(camera->position);

  camera->world_up[0] = 0.0f;
  camera->world_up[1] = 1.0f;
  camera->world_up[2] = 0.0f;

  camera->yaw   = -90.0f;
  camera->pitch = 0.0f;

  camera_update_vectors(camera);
}

internal Frustum camera_extract_frustum(Camera *camera) {
  Frustum frustum;

  mat4 *vp = &camera->view_proj;

  frustum.planes[0].normal[0] = (*vp)[0][3] + (*vp)[0][0];
  frustum.planes[0].normal[1] = (*vp)[1][3] + (*vp)[1][0];
  frustum.planes[0].normal[2] = (*vp)[2][3] + (*vp)[2][0];
  frustum.planes[0].distance  = (*vp)[3][3] + (*vp)[3][0];

  frustum.planes[1].normal[0] = (*vp)[0][3] - (*vp)[0][0];
  frustum.planes[1].normal[1] = (*vp)[1][3] - (*vp)[1][0];
  frustum.planes[1].normal[2] = (*vp)[2][3] - (*vp)[2][0];
  frustum.planes[1].distance  = (*vp)[3][3] - (*vp)[3][0];

  frustum.planes[2].normal[0] = (*vp)[0][3] + (*vp)[0][1];
  frustum.planes[2].normal[1] = (*vp)[1][3] + (*vp)[1][1];
  frustum.planes[2].normal[2] = (*vp)[2][3] + (*vp)[2][1];
  frustum.planes[2].distance  = (*vp)[3][3] + (*vp)[3][1];

  frustum.planes[3].normal[0] = (*vp)[0][3] - (*vp)[0][1];
  frustum.planes[3].normal[1] = (*vp)[1][3] - (*vp)[1][1];
  frustum.planes[3].normal[2] = (*vp)[2][3] - (*vp)[2][1];
  frustum.planes[3].distance  = (*vp)[3][3] - (*vp)[3][1];

  frustum.planes[4].normal[0] = (*vp)[0][2];
  frustum.planes[4].normal[1] = (*vp)[1][2];
  frustum.planes[4].normal[2] = (*vp)[2][2];
  frustum.planes[4].distance  = (*vp)[3][2];

  frustum.planes[5].normal[0] = (*vp)[0][3] - (*vp)[0][2];
  frustum.planes[5].normal[1] = (*vp)[1][3] - (*vp)[1][2];
  frustum.planes[5].normal[2] = (*vp)[2][3] - (*vp)[2][2];
  frustum.planes[5].distance  = (*vp)[3][3] - (*vp)[3][2];

  for (int i = 0; i < 6; i++) {
    f32 length =
        sqrtf(frustum.planes[i].normal[0] * frustum.planes[i].normal[0] +
              frustum.planes[i].normal[1] * frustum.planes[i].normal[1] +
              frustum.planes[i].normal[2] * frustum.planes[i].normal[2]);

    if (length > 0.000001f) {
      f32 inv_len = 1.0f / length;
      frustum.planes[i].normal[0] *= inv_len;
      frustum.planes[i].normal[1] *= inv_len;
      frustum.planes[i].normal[2] *= inv_len;
      frustum.planes[i].distance *= inv_len;
    }
  }

  return frustum;
}

inline internal void _camera_update_view_proj(Camera *camera) {
  glm_mat4_mul(camera->projection_matrix, camera->view_matrix,
               camera->view_proj);
}


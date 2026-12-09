#version 430 core

#include "voxel_common.glsl.h"

layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
layout (location = 2) in vec2 a_uv;
layout (location = 3) in mat4 a_transform;
layout (location = 7) in uint a_data;

layout(std430, binding = 0) readonly buffer ssbo_texture_indices
{
    uint texture_indices[];
};

uniform mat4 mat_perspective;
out vec4 pos;
out vec2 uv;
out vec3 normal;
out flat uint face_index;

void main()
{
    pos = vec4(a_pos, 1.0);
    uv = a_uv;
    normal = a_normal;
    face_index = texture_indices[(a_data & MASK_BLOCK_ID) * BLOCK_FACES_MAX];

    gl_Position = a_transform * pos;
}

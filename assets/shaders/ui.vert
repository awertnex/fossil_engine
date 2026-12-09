#version 430 core

layout (location = 0) in vec2 a_uv_pos;
layout (location = 1) in vec2 a_uv_size;
layout (location = 2) in vec2 a_pos;
layout (location = 3) in vec2 a_size;

out vec2 uv;

const vec2 unit_quad_pos[4] = vec2[4](
    vec2(0.0f, -1.0f),
    vec2(0.0f, 0.0f),
    vec2(1.0f, 0.0f),
    vec2(1.0f, -1.0f));

const vec2 unit_quad_uv[4] = vec2[4](
    vec2(0.0f, 1.0f),
    vec2(0.0f, 0.0f),
    vec2(1.0f, 0.0f),
    vec2(1.0f, 1.0));

void main()
{
    gl_Position = vec4(unit_quad_pos[gl_VertexID] * a_size + a_pos, 0.0, 1.0);
    uv = unit_quad_uv[gl_VertexID] * a_uv_size + a_uv_pos;
}

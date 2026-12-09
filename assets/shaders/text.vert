#version 430 core

layout (location = 0) in vec2 a_pos;
layout (location = 1) in uint a_char_index;
layout (location = 2) in uint a_color;

uniform vec2 font_size;
uniform int draw_shadow;
uniform vec4 shadow_color;
uniform vec2 shadow_offset;
out vec2 uv;
out flat uint char_index;
out vec4 vs_color;
const float inv_255 = 1.0 / 255.0;

const vec2 unit_quad_pos[4] = vec2[4](
        vec2(0.0, -1.0),
        vec2(0.0, 0.0),
        vec2(1.0, 0.0),
        vec2(1.0, -1.0));

const vec2 unit_quad_uv[4] = vec2[4](
        vec2(0.0, 1.0),
        vec2(0.0, 0.0),
        vec2(1.0, 0.0),
        vec2(1.0, 1.0));

void main()
{
    vec2 fixup = vec2(-1.0, 1.0);

    if (!bool(draw_shadow))
    {
        gl_Position = vec4(unit_quad_pos[gl_VertexID] * font_size +
                fixup + a_pos, 0.0, 1.0);
        vs_color = vec4(
                float((a_color >> 0x18) & 0xff),
                float((a_color >> 0x10) & 0xff),
                float((a_color >> 0x08) & 0xff),
                float((a_color >> 0x00) & 0xff)) * inv_255;
    }
    else
    {
        gl_Position = vec4(unit_quad_pos[gl_VertexID] * font_size +
                fixup + a_pos +
                vec2(shadow_offset.x, -shadow_offset.y), 0.0, 1.0);
        vs_color = shadow_color;
    }

    uv = unit_quad_uv[gl_VertexID];
    char_index = a_char_index;
}

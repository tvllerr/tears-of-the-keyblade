#version 450
// Sora in TotK (s319 fx): KH2's effects (runtime/sora_fx_win.c, ported from Sora in BotW's sora_fx.c VERT_SRC). The
// game thread places every vertex in the world (relative to an origin near Sora); mvp holds the camera relative to the
// same origin (sora_draw_win.c build_mvp, in double). The vertex carries KH2's own colour (UNORM rgba).
layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(push_constant) uniform P { mat4 mvp; vec4 k, t, o, q; } pc;
layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_col;

void main() {
    v_uv = uv;
    v_col = col;
    gl_Position = pc.mvp * vec4(pos, 1.0);
}

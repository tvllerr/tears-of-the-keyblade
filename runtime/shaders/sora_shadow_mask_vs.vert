#version 450
// Sora in TotK: his drop shadow, pass 1 (runtime/sora_draw_win.c shadow_mask). Sora's skinned body (the body pass's own
// vertex buffer: positions relative to his feet, world axes) seen from straight below with an orthographic camera into a
// small depth image of ours: x, z across the image (mvp[0].x = 1 / the half size in metres), the depth = how high the
// body is above mvp[0].y (scaled by mvp[0].z), so the depth test (LESS) keeps the LOWEST body point over each cell and
// 1.0 (the clear) = no body there. KH2 does the same kind of thing with a pose-following shadow model (P_EX100.mdlx's
// second model, type 4, skinned to the same 228 bones); the body itself stands in for it here.
layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 uv;
layout(push_constant) uniform P { mat4 mvp; vec4 k, t, o, q; } pc;
layout(location = 0) out vec2 v_uv;

void main() {
    v_uv = uv;
    float ih = pc.mvp[0].x;
    gl_Position = vec4(pos.x * ih, pos.z * ih, clamp((pos.y - pc.mvp[0].y) * pc.mvp[0].z, 0.0, 1.0), 1.0);
}

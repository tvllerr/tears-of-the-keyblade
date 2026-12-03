#version 450
// Sora in TotK: Sora's body (runtime/sora_draw_win.c). The vertices are skinned on the game thread, relative to the
// actor's feet (s217 of Sora in BotW: no float32 cancellation of world coordinates of thousands of metres); mvp holds
// the camera relative to the same feet, made in double on the CPU. (step 7) The smooth normal (world axes, 0: none)
// and the position relative to the feet go on to the fragment shader for the light.
layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 nrm;
layout(push_constant) uniform P { mat4 mvp; vec4 k, t, o, q; } pc;
layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec3 v_n;
layout(location = 2) out vec3 v_p;

void main() {
    v_uv = uv;
    v_n = nrm;
    v_p = pos;
    gl_Position = pc.mvp * vec4(pos, 1.0);
}

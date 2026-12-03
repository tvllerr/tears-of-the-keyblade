#version 450
// Sora in TotK: his drop shadow, pass 1 (see sora_shadow_mask_vs.vert). Only the depth is written; the alpha-tested cards
// (hair, the Keyblade chain) cut their shape out as the body pass does (k.x = the alpha cut).
layout(location = 0) in vec2 v_uv;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform P { mat4 mvp; vec4 k, t, o, q; } pc;

void main() {
    if (texture(tex, v_uv).a < pc.k.x) discard;
}

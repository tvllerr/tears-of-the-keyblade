#version 450
// Sora in TotK (s320 menu A1): KH2's pause-menu quads (runtime/sora_camp_win.c), Sora in BotW's sora_hud.c
// CAMP_FRAG_SRC. wrap = (l, r, t, b): u = l + mod(u - l, r - l) when r > l (OpenKH's UV scroll), the same for v.
// a.x = 1: solid colour (no texture). a.y = 1: the target is an sRGB format, so the sRGB-encoded colour is decoded first
// (the hardware encodes it again; sora_hud_fs.frag's o.x). The output is premultiplied like the HUD's: the three
// pipelines (normal / add / subtract) differ in the blend only; on HDR10 vk_hdr.c's menu image takes premultiplied sRGB
// colour over a clear 0 and composes it at the HUD's white (shaders/hdr_ui.frag).
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform P { vec4 a; } pc;
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_col;
layout(location = 2) flat in vec4 v_wrap;
layout(location = 0) out vec4 o;

vec3 srgb_decode(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045)));
}

void main() {
    vec2 uv = v_uv;
    if (v_wrap.y > v_wrap.x) uv.x = v_wrap.x + mod(uv.x - v_wrap.x, v_wrap.y - v_wrap.x);
    if (v_wrap.w > v_wrap.z) uv.y = v_wrap.z + mod(uv.y - v_wrap.z, v_wrap.w - v_wrap.z);
    vec4 c = pc.a.x > 0.5 ? v_col : texture(tex, uv) * v_col;
    if (c.a < 0.004) discard;
    float a = min(c.a, 1.0);
    vec3 rgb = min(c.rgb, vec3(1.0));
    if (pc.a.y > 0.5) rgb = srgb_decode(rgb);
    o = vec4(rgb * a, a);
}

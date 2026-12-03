#version 450
// Sora in TotK (s319 fxhdr): KH2's additive effects in HDR10's float picture (runtime/sora_fx_win.c sora_fx_hdr_vk).
// pic = the game's float picture (vk_hdr.c's source: linear Rec. 709, the HUD's white at 1.0), read at this pixel +
// the crop offset; acc = the additive batches' light this frame (KH2's colour x alpha, display values, summed), drawn
// at the crop's size. The light is added as on the SDR swapchain (a UNORM target: KH2's PS2 blending adds display
// values): in display (sRGB-encoded) units of the picture's white p.x, so the same light looks as strong as in SDR up
// to that white; above it the sum keeps going (an HDR highlight) up to p.y picture whites (p.y <= 0: no limit here, the
// encode's display peak). Pixels the effects did not touch come out as the picture.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
layout(binding = 0) uniform sampler2D pic;
layout(binding = 1) uniform sampler2D acc;
layout(push_constant) uniform P { ivec4 off; vec4 p; } pc;

vec3 srgb_decode(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045)));
}
vec3 srgb_encode(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, greaterThan(c, vec3(0.0031308)));
}

void main() {
    ivec2 at = ivec2(gl_FragCoord.xy);
    vec3 c = max(texelFetch(pic, at + pc.off.xy, 0).rgb, vec3(0.0));
    vec3 a = max(texelFetch(acc, at, 0).rgb, vec3(0.0));
    if (max(max(a.r, a.g), a.b) > 0.0) {
        vec3 x = c / pc.p.x;
        vec3 r = srgb_decode(srgb_encode(x) + a);
        if (pc.p.y > 0.0) r = min(r, max(x, vec3(pc.p.y)));
        c = r * pc.p.x;
    }
    o = vec4(c, 1.0);
}

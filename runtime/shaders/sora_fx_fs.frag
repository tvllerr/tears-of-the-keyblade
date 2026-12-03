#version 450
// Sora in TotK (s319 fx): KH2's effects (runtime/sora_fx_win.c, ported from Sora in BotW's sora_fx.c FRAG_SRC). KH2's
// texture x the vertex colour, KH2's alpha test (k.x), blended by the pipeline (additive or alpha, per batch).
// The scene depth (k.z = 1) as Sora's body (sora_body_fs.frag): TotK's 3D-scene depth copy at this pixel's scene texel
// (zm, zs), turned into the distance along the view axis (zl); a surface nearer than the effect's own distance by more
// than the bias k.w + 0.2 % hides the pixel (BotW's effect bias: 0.05 + 0.2 %). Sora's own depth (the attachment) hides
// what is behind his body.
// Colour: KH2's effect colours are display values (PS2 blending in gamma space). o.x = 1: the target encodes sRGB
// itself, so the value is decoded first (the same picture as on an UNORM target); o.z = the picture's white in the
// target's units (HDR10's menu image: the game's white against the HUD's, the body's o.z), applied in linear light.
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_col;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(set = 1, binding = 0) uniform sampler2D zdepth;
layout(push_constant) uniform P { mat4 mvp; vec4 k, t, o, q; } pc;
layout(set = 1, binding = 2) uniform U { vec4 zm, zl, cr, cu, cb, lp, lq, zs, s0, s1, s2, s3, s4; } u;   // the body's

vec3 srgb_decode(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045)));
}
vec3 srgb_encode(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, greaterThan(c, vec3(0.0031308)));
}

void main() {
    vec4 c = texture(tex, v_uv) * v_col;
    if (c.a <= pc.k.x) discard;
    if (pc.k.z > 0.5 && u.zs.x >= 1.0) {   // (s319 fxhdr: the float picture's pass may meet a block without a scene)
        vec4 zm = pc.o.w > 0.5 ? pc.t : u.zm;   // (s319 fxhdr) o.w = 1: the float picture's own pixel -> scene texel map in t
        ivec2 at = clamp(ivec2(gl_FragCoord.xy * zm.xy + zm.zw), ivec2(0), ivec2(u.zs.xy) - 1);
        float d = texelFetch(zdepth, at, 0).r, den = u.zl.z + u.zl.w * d;
        float ts = abs(den) > 1e-30 ? (u.zl.x + u.zl.y * d) / den : 1e30;
        float me = 1.0 / gl_FragCoord.w;
        if (ts > 0.0 && ts < me - (pc.k.w + 0.002 * me)) discard;
    }
    vec3 rgb = clamp(c.rgb, 0.0, 1.0);
    if (pc.o.x > 0.5 || pc.o.z != 1.0) {
        vec3 lin = srgb_decode(rgb) * pc.o.z;
        rgb = pc.o.x > 0.5 ? lin : srgb_encode(clamp(lin, 0.0, 1.0));
    }
    // o.y = 1: an additive batch into HDR10's menu image. That image is premultiplied and its composite
    // (runtime/shaders/hdr_ui.frag) skips alpha 0 and blends "over", so light added with no coverage would never show:
    // the light goes in premultiplied with the coverage of its brightest channel (pipeline: colour ONE / ONE, alpha
    // ONE / 1 - src), over the picture as a "lighten" (the picture behind darkens by that coverage; GUESS of the best fit)
    if (pc.o.y > 0.5) {
        vec3 e = rgb * c.a;
        o = vec4(e, max(max(e.r, e.g), e.b));
    } else
        o = vec4(rgb, c.a);
}

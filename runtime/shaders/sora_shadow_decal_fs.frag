#version 450
// Sora in TotK: his drop shadow, pass 2 (runtime/sora_draw_win.c), a decal on TotK's own scene. For each pixel the scene
// depth copy (set 1 binding 0, runtime/sora_scene_win.c, the same mapping as the body's occlusion test: zm, zl, zs) gives
// the distance along the view axis; the camera (cr / cu / cb: right, up, back in the world; pc.q = the eye relative to
// his feet; s0.xy = the tangents of the half view angles) turns it into the world point g of the surface seen there,
// relative to his feet. A surface point inside the shadow's box (|x|, |z| <= half, from drop metres below his feet up to
// yhi) is darkened when Sora is straight above it (light from straight up, GUESS):
//   mode 1 (KH2's way, a pose-following shape): the mask of pass 1 (set 0, his lowest body point per cell, seen from
//     below) has a body cell over g that is not below g by more than 0.3 m; 17 taps over a disc of blur0 + blur_k * h
//     metres soften the edge (h = how far the surface lies below his feet).
//   mode 2 (a round blob, Sora in BotW's disc): full inside 55 % of the radius, soft to the rim; the radius shrinks to
//     min_scale at fade_h.
//   mode 3: both, the blob at t.z of the darkness (his shape stays visible when the camera looks over his shoulder).
// The darkness is strength * coverage, fading to min_alpha * strength at fade_h metres below his feet; the colour is
// black, so the blend (src alpha, the body pass's blended phase) darkens the picture. Things in front of the shadow are
// the scene surface there, not under him: they stay as they are (the shadow is hidden behind them).
// In the per-present uniform block (rev2 F3: no push constants beyond 128 bytes): s0 = (tan x, tan y, viewport x, y);
// s1 = (viewport w, h, half, ylo); s2 = (yhi, strength, fade_h, min_alpha); s3 = (drop, blur0, blur_k, mode);
// s4 = (blob radius, min_scale, blob share in mode 3, -).
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D mask;
layout(set = 1, binding = 0) uniform sampler2D zdepth;
layout(push_constant) uniform P { mat4 mvp; vec4 k, t, o, q; } pc;
layout(set = 1, binding = 2) uniform U { vec4 zm, zl, cr, cu, cb, lp, lq, zs, s0, s1, s2, s3, s4; } u;   // (rev2 F3) per present

// 1 when the mask has a body point over xz (metres from his feet) that is above (or at most 0.3 m below) height gy
float covered(vec2 xz, float gy) {
    float half_m = u.s1.z;
    vec2 uv = xz / half_m * 0.5 + 0.5;
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) return 0.0;
    float d = textureLod(mask, uv, 0.0).r;
    if (d >= 1.0) return 0.0;
    float low = u.s1.w + d * (u.s2.x - u.s1.w);
    return low >= gy - 0.3 ? 1.0 : 0.0;
}

void main() {
    ivec2 at = clamp(ivec2(gl_FragCoord.xy * u.zm.xy + u.zm.zw), ivec2(0), ivec2(u.zs.xy) - 1);
    float d = texelFetch(zdepth, at, 0).r, den = u.zl.z + u.zl.w * d;
    if (abs(den) < 1e-30) discard;
    float ts = (u.zl.x + u.zl.y * d) / den;
    if (!(ts > 0.0) || ts > 5000.0) discard;
    vec2 ndc = (gl_FragCoord.xy - u.s0.zw) / u.s1.xy * 2.0 - 1.0;
    vec3 dir = -u.cb.xyz + ndc.x * u.s0.x * u.cr.xyz - ndc.y * u.s0.y * u.cu.xyz;
    vec3 g = pc.q.xyz + dir * ts;   // the surface seen at this pixel, relative to his feet
    float half_m = u.s1.z;
    if (abs(g.x) > half_m || abs(g.z) > half_m || g.y < -u.s3.x || g.y > u.s2.x) discard;
    float h = max(-g.y, 0.0);   // how far below his feet the surface is
    float f = clamp(h / max(u.s2.z, 1e-3), 0.0, 1.0);
    float cov = 0.0, blob = 0.0;
    if (u.s3.w > 1.5) {
        float r = u.s4.x * (1.0 - (1.0 - u.s4.y) * f);
        blob = 1.0 - smoothstep(0.55, 1.0, length(g.xz) / max(r, 1e-3));
    }
    if (u.s3.w < 1.5 || u.s3.w > 2.5) {
        float r = u.s3.y + u.s3.z * h;
        cov = covered(g.xz, g.y);
        const float c = 0.70710678;
        const vec2 ring[8] = vec2[8](vec2(1, 0), vec2(c, c), vec2(0, 1), vec2(-c, c), vec2(-1, 0), vec2(-c, -c), vec2(0, -1), vec2(c, -c));
        const vec2 ring2[8] = vec2[8](vec2(0.92388, 0.38268), vec2(0.38268, 0.92388), vec2(-0.38268, 0.92388), vec2(-0.92388, 0.38268),
                                      vec2(-0.92388, -0.38268), vec2(-0.38268, -0.92388), vec2(0.38268, -0.92388), vec2(0.92388, -0.38268));
        for (int i = 0; i < 8; i++) cov += covered(g.xz + ring[i] * (0.5 * r), g.y) + covered(g.xz + ring2[i] * r, g.y);
        cov /= 17.0;
    }
    cov = u.s3.w > 2.5 ? max(cov, blob * u.s4.z) : u.s3.w > 1.5 ? blob : cov;
    float a = u.s2.y * cov * mix(1.0, u.s2.w, f);
    if (a < 0.004) discard;
    o = vec4(0.0, 0.0, 0.0, a);
}

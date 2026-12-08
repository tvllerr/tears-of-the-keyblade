#version 450
// Sora in TotK: Sora's body (runtime/sora_draw_win.c). The baked KH2 texture, alpha-tested (k.x), the blended phase's
// alpha (k.y = 1) or opaque, the tint of sora_draw_tint (t: rgb + amount, the BotW formula). o.x = 1: the target is an
// sRGB format (the hardware encodes), else the colour is written sRGB-encoded (the HDR10 menu image, an UNORM swapchain).
//
// (step 7) The scene depth (k.z = 1): TotK's 3D-scene depth copied by the replay (runtime/sora_scene_win.c), read at
// this pixel's scene texel (gl_FragCoord.xy * zm.xy + zm.zw, zs = its size) and turned into the distance along the view
// axis, t = (zl.x + zl.y d) / (zl.z + zl.w d); a surface nearer than Sora's own (1 / gl_FragCoord.w: his projection's
// clip w is that distance) by more than the bias k.w + 1 % hides the pixel.
// The light (o.y = 1; every value a GUESS): the game's picture around him, averaged to 2x2 by the probe (binding 1,
// level 4: sora_draw_probe_vk), stands for the light where he is. Its mean luminance in the picture's white (lq.w)
// times lp.x, clamped to lp.y..lp.z, is his light; the brighter side of the 2x2 turns a key light toward it (lq.z),
// otherwise from above and the camera's side. Half-lambert key (lq.y) + ambient (lq.x) dimmed on faces turned down,
// as BotW's light style 3. The smooth normal (0: two-sided cards) or the triangle's own, facing the camera. The result
// is linear, scaled by the picture's white in the target's units (o.z: HDR10's game white against the HUD's).
// o.w = 0: no probe this frame (lighting at a middle level, 0.5).
// (rev2 F3) Only mvp, k, t, o and q (the eye relative to the feet) are push constants (128 bytes, Vulkan's minimum);
// zm .. zs are the per-present uniform block u (set 1 binding 2), the same values; cr / cu / cb's w is unused there.
// (s319 shadow) The light's colour (zs.z > 0): the probe's average colour at luminance 1, mixed in by zs.z and kept within
// 1 +- zs.w per channel (luminance 1 again after), so he picks up teal by the crystals or warm by a fire but is never
// strongly coloured. zs.z = 0: brightness only, as before (every value a GUESS).
// (s321 light) l0 .. l3 = Legend of Kairi's time-of-day block (sora_draw_light; l0.w = style, 0 = none: all of the above
// unchanged). With it the key light comes from LoK's sun (l0.xyz, world: the sun by TotK's hour, the moon at night)
// instead of the probe's gradient, and the light takes LoK's hue: the sun's on the lit side, the ambient top's on the shade
// side (LoK light_of's two colours: style 1 a soft edge max(N.L, 0), 2 the toon edge 0.15..0.25, 3 half-lambert), each at
// luminance 1 (the probe keeps the brightness: day / night / caves stay TotK's), mixed in by LoK's amount (l1.w); then
// LoK's lightsat on the texture colour (l3.w, the same formula; LoK: after its light, a multiplier near grey). The
// luminance step is Tears' (GUESS): LoK's light is Sora's whole light, here the probe's brightness stays.
// (s321 ghost) k.y >= 2 = a ghost pass (sora_draw_win.c ghost_passes, BotW s48): the test above inverted (only the
// fragments the scene depth hides; none without the scene depth), written at alpha k.y - 2.
// (s323 fire, gap audit J1) LoK's firelight (sw-a41 runtime/sora_draw.c FRAG_SRC, "(firelight)"): one point light from the
// DLL (sora_draw_point_light), pl0 = its place relative to the eye (+ q = relative to the feet, as v_p) + reach (m), pl1 =
// rgb + strength (0 = none: nothing changes). LoK's formula on the lit colour: the texture colour times it is added,
// fading (1 - d / reach)^2 and with the facing (wrapped: 0.3 on the far side). LoK adds in its target's sRGB codes; Tears
// does the same on the picture-white-relative colour (encode, add, decode). LoK: only in the lit path, so here too.
// (s323 fire, J2) LoK's flamefront ("(flamefront)"): up to two burning fires (ff0 / ff1: the flame's centre relative to the
// eye + radius, 0 = none). Where such a flame is NEARER the camera than this pixel of the body and the pixel lies in the
// flame's disc on screen, the flame's own pixels in the game's picture (scol, set 1 binding 3: sora_draw_win.c scol_copy;
// bright and coloured: max above ff2.y, saturation 0.25..0.6) go back over him (the colour blended to the picture's, by
// ff2.x). ff2.x = 0 (or no scene depth, or a ghost pass) = nothing changes. ff3 = the picture's rectangle in the target.
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec3 v_n;
layout(location = 2) in vec3 v_p;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(set = 1, binding = 0) uniform sampler2D zdepth;
layout(set = 1, binding = 1) uniform sampler2D probe;
layout(push_constant) uniform P { mat4 mvp; vec4 k, t, o, q; } pc;
layout(set = 1, binding = 2) uniform U { vec4 zm, zl, cr, cu, cb, lp, lq, zs, s0, s1, s2, s3, s4, l0, l1, l2, l3,
                                         pl0, pl1, ff0, ff1, ff2, ff3; } u;   // (rev2 F3) per present; (s323 fire) pl*, ff*
layout(set = 1, binding = 3) uniform sampler2D scol;   // (s323 fire) the game's picture (flamefront)

vec3 srgb_decode(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045)));
}
vec3 srgb_encode(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, greaterThan(c, vec3(0.0031308)));
}
vec3 probe_rgb(int x, int y) {
    vec3 c = max(texelFetch(probe, ivec2(x, y), 4).rgb, vec3(0.0));
    if (u.lp.w > 0.5) c = srgb_decode(clamp(c, 0.0, 1.0));
    return c;
}
float probe_lum(int x, int y) {
    return dot(probe_rgb(x, y), vec3(0.2126, 0.7152, 0.0722)) / max(u.lq.w, 1e-3);
}
// (s323 fire, J2) LoK's flamefront: how much of the picture goes back over this pixel (0 = none), and the picture's colour
// in the body's linear units (*sc)
float flame_front(out vec3 sc) {
    sc = vec3(0.0);
    if (u.ff2.x <= 0.0 || pc.k.z < 0.5 || pc.k.y > 1.5) return 0.0;
    float ze0 = 1.0 / gl_FragCoord.w, fa = 0.0;
    for (int i = 0; i < 2; i++) {
        vec4 ff = i == 0 ? u.ff0 : u.ff1;
        // (s324 ghostcrash) no `continue` in this loop: with it, NVIDIA's compiler (driver 617.14, nvgpucomp64.dll
        // +0x3c56354) crashed building the ghost prepass (sora_draw_win.c ghost_pipe, colour write mask 0 = the colour
        // output is dead). The same test as one nested block: the same result for every pixel.
        vec3 fp = ff.xyz + pc.q.xyz;   // (relative to the actor's feet, as pc.mvp takes)
        vec4 cf = pc.mvp * vec4(fp, 1.0), ct = pc.mvp * vec4(fp + vec3(0.0, ff.w, 0.0), 1.0);
        if (ff.w > 0.0 && cf.w > 0.05 && ct.w > 0.05 && cf.w <= ze0 - 0.15) {   // (else the flame is not in front of this pixel)
            vec2 sf = u.ff3.xy + (cf.xy / cf.w * 0.5 + 0.5) * u.ff3.zw, st = u.ff3.xy + (ct.xy / ct.w * 0.5 + 0.5) * u.ff3.zw;
            float rp = max(length(st - sf), 1.0), dp = length(gl_FragCoord.xy - sf);
            fa = max(fa, 1.0 - smoothstep(0.7, 1.15, dp / rp));
        }
    }
    if (fa <= 0.0) return 0.0;
    vec2 uv = (gl_FragCoord.xy - u.ff3.xy) / max(u.ff3.zw, vec2(1.0));
    vec3 raw = max(textureLod(scol, uv, 0.0).rgb, vec3(0.0));
    vec3 pic = u.lp.w > 0.5 ? srgb_decode(clamp(raw, 0.0, 1.0)) : raw / max(u.lq.w, 1e-3);   // (linear, the picture's white = 1)
    vec3 c = clamp(srgb_encode(clamp(pic, 0.0, 1.0)), 0.0, 1.0);   // (LoK's test on the finished picture's codes: GUESS)
    float mx = max(c.r, max(c.g, c.b)), mn = min(c.r, min(c.g, c.b)), sat = mx > 1e-3 ? (mx - mn) / mx : 0.0;
    sc = clamp(pic, 0.0, 1.0) * pc.o.z;
    return clamp(smoothstep(u.ff2.y, 1.0, mx) * smoothstep(0.25, 0.6, sat) * fa * u.ff2.x, 0.0, 1.0);
}

void main() {
    vec4 c = texture(tex, v_uv);
    vec3 ng = cross(dFdx(v_p), dFdy(v_p));   // (before any discard: derivatives need the whole quad)
    if (c.a < pc.k.x) discard;
    bool gh = pc.k.y > 1.5;   // (s321 ghost) a ghost pass: only the parts the scene hides, at alpha k.y - 2
    if (pc.k.z > 0.5) {
        ivec2 at = clamp(ivec2(gl_FragCoord.xy * u.zm.xy + u.zm.zw), ivec2(0), ivec2(u.zs.xy) - 1);
        float d = texelFetch(zdepth, at, 0).r, den = u.zl.z + u.zl.w * d;
        float ts = abs(den) > 1e-30 ? (u.zl.x + u.zl.y * d) / den : 1e30;
        float me = 1.0 / gl_FragCoord.w;
        bool hid = ts > 0.0 && ts < me - (pc.k.w + 0.01 * me);
        if (hid != gh) discard;
    } else if (gh) discard;
    float oa = gh ? clamp(pc.k.y - 2.0, 0.0, 1.0) : pc.k.y > 0.5 ? c.a : 1.0;
    vec3 rgb = c.rgb;
    if (pc.t.w > 0.0) rgb = mix(rgb, pc.t.rgb * (0.35 + 0.65 * dot(rgb, vec3(0.3, 0.59, 0.11))), pc.t.w * 0.85)
                            + pc.t.rgb * pc.t.w * 0.45;
    rgb = clamp(rgb, 0.0, 1.0);
    vec3 fsc;
    float ffa = flame_front(fsc);   // (s323 fire, J2) 0 = none: everything below as before
    if (pc.o.y < 0.5) {   // the step-4 look
        if (ffa > 0.0) rgb = srgb_encode(mix(srgb_decode(rgb), fsc, ffa));
        if (pc.o.x > 0.5) rgb = srgb_decode(rgb);
        o = vec4(rgb, oa);
        return;
    }
    if (u.l0.w > 0.5 && abs(u.l3.w) > 1e-4)   // (s321 light) LoK lightsat, its formula on the texture colour (sRGB, as LoK's)
        rgb = clamp(mix(vec3(dot(rgb, vec3(0.3, 0.59, 0.11))), rgb, 1.0 + u.l3.w), 0.0, 1.0);
    vec3 lin = srgb_decode(rgb);
    // the normal: the smooth one, else the triangle's; both turned toward the camera's side of the triangle
    vec3 eye = pc.q.xyz;
    if (dot(ng, ng) < 1e-30) ng = eye - v_p;
    ng = normalize(ng);
    if (dot(ng, eye - v_p) < 0.0) ng = -ng;
    vec3 N = dot(v_n, v_n) > 1e-8 ? normalize(v_n) : ng;
    if (dot(N, ng) < 0.0) N = -N;
    // the world's light around him
    float l00 = probe_lum(0, 0), l10 = probe_lum(1, 0), l01 = probe_lum(0, 1), l11 = probe_lum(1, 1);
    float sum = l00 + l10 + l01 + l11;
    float E = pc.o.w > 0.5 ? clamp(sum * 0.25 * u.lp.x, u.lp.y, u.lp.z) : 0.5;
    float gx = pc.o.w > 0.5 ? ((l10 + l11) - (l00 + l01)) / (sum + 1e-4) : 0.0;
    float gy = pc.o.w > 0.5 ? ((l00 + l10) - (l01 + l11)) / (sum + 1e-4) : 0.0;
    vec3 lc = normalize(vec3(gx * u.lq.z, 0.55 + gy * u.lq.z, 0.65));   // camera space: right, up, toward the camera
    vec3 L = normalize(lc.x * u.cr.xyz + lc.y * u.cu.xyz + lc.z * u.cb.xyz);
    bool tod = u.l0.w > 0.5 && dot(u.l0.xyz, u.l0.xyz) > 1e-8;   // (s321 light) LoK's sun
    if (tod) L = normalize(u.l0.xyz + vec3(0.0, 1e-6, 0.0));
    float h = dot(N, L) * 0.5 + 0.5;
    float hemi = mix(0.7, 1.0, N.y * 0.5 + 0.5);
    vec3 tint = vec3(1.0);
    if (pc.o.w > 0.5 && u.zs.z > 0.0) {
        const vec3 lw = vec3(0.2126, 0.7152, 0.0722);
        vec3 avg = probe_rgb(0, 0) + probe_rgb(1, 0) + probe_rgb(0, 1) + probe_rgb(1, 1);
        float la = dot(avg, lw);
        if (la > 1e-5) {
            tint = clamp(mix(vec3(1.0), avg / la, u.zs.z), vec3(1.0 - u.zs.w), vec3(1.0 + u.zs.w));
            tint /= max(dot(tint, lw), 1e-3);
        }
    }
    if (tod) {   // (s321 light) LoK light_of's colours, hue only
        const vec3 lw = vec3(0.2126, 0.7152, 0.0722);
        float d = dot(N, L), st = u.l0.w;
        vec3 sun = max(u.l1.rgb, vec3(0.0)), shade = max(u.l2.rgb, vec3(0.0));
        sun /= max(dot(sun, lw), 1e-3), shade /= max(dot(shade, lw), 1e-3);
        float e = st < 1.5 ? max(d, 0.0) : st < 2.5 ? smoothstep(0.15, 0.25, d) : h * h;
        vec3 hue = mix(vec3(1.0), mix(shade, sun, e), clamp(u.l1.w, 0.0, 1.0));
        tint *= clamp(hue, vec3(0.0), vec3(2.0));
    }
    lin *= E * (u.lq.x * hemi + u.lq.y * h * h) * pc.o.z * tint;
    if (u.pl1.w > 0.0) {   // (s323 fire, J1) LoK's firelight
        vec3 lp = u.pl0.xyz + pc.q.xyz - v_p;
        float dl = length(lp), at = clamp(1.0 - dl / max(u.pl0.w, 1e-3), 0.0, 1.0);
        float nd = max(dot(N, lp / max(dl, 1e-4)), 0.0) * 0.7 + 0.3;
        float wt = max(pc.o.z, 1e-3);
        vec3 sv = srgb_encode(clamp(lin / wt, 0.0, 1.0)) + c.rgb * u.pl1.rgb * (u.pl1.w * at * at * nd);
        lin = srgb_decode(clamp(sv, 0.0, 1.0)) * wt;
    }
    lin = clamp(lin, 0.0, 1.0);
    if (ffa > 0.0) lin = mix(lin, fsc, ffa);   // (s323 fire, J2) LoK: blend straight to the flame's colour
    o = vec4(pc.o.x > 0.5 ? lin : srgb_encode(lin), oa);
}

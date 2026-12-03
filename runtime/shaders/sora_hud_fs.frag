#version 450
// Sora in TotK: KH2's HUD (runtime/sora_hud_win.c), Sora in BotW's sora_hud.c fragment shader (modes 0-6 of it).
// a = (cut, L, rmid, mode). mode 1: the HP path clip - path coordinate s = x + L along the bar (x < 0, y > 0), then
// L + angle * rmid around the ring from 6 o'clock counter-clockwise on screen (6 -> 3 -> 12 -> 9); keep s >= cut.
// mode 2: the MP bar, keep x >= cut. mode 3: the portrait, keep inside the circle of radius cut.
// (s320 lockon) mode 4: additive (no clip; the output alpha is 0, so the premultiplied blend adds the colour and keeps
// the target's alpha / the HDR10 menu image's coverage): the lock-on icon's glow parts (lock.bin blend 1), as sora_hud.c.
// (s321 e1) mode 5: KH2's CIRCLE_MASK on a party plate's arc (sora_hud.c s57): keep the angle from 6 o'clock
// atan2(|x|, y) <= cut.
// (s320 hud2) mode 6: KH2's SECTOR_MASK on the Drive fill, a = (angle, pivot x, pivot y): drop what falls inside the
// 50 x 120 rectangle [-50, 0] x [-120, 0] around the pivot turned by angle (sora_hud.c's mode 6, hudbake DriveKeep).
// o.x = 1: the target is an sRGB format, so the sRGB-encoded colour is decoded first (the hardware encodes it again).
// The output is premultiplied (the pipeline blends ONE / ONE_MINUS_SRC_ALPHA): on HDR10 vk_hdr.c's menu image takes
// premultiplied sRGB colour over a clear 0 and composes it at the HUD's white (shaders/hdr_ui.frag).
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_col;
layout(location = 2) in vec2 v_loc;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform P { vec4 a; vec4 o; } pc;

vec3 srgb_decode(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045)));
}

void main() {
    vec4 c = texture(tex, v_uv) * v_col;
    float mode = pc.a.w;
    if (mode > 0.5 && mode < 1.5) {
        float s;
        if (v_loc.x < 0.0 && v_loc.y > 0.0) s = v_loc.x + pc.a.y;
        else {
            float th = atan(v_loc.x, v_loc.y);
            if (th < 0.0) th += 6.2831853;
            s = pc.a.y + th * pc.a.z;
        }
        if (s < pc.a.x) discard;
    } else if (mode > 1.5 && mode < 2.5) {
        if (v_loc.x < pc.a.x) discard;
    } else if (mode > 2.5 && mode < 3.5) {
        if (dot(v_loc, v_loc) > pc.a.x * pc.a.x) discard;
    } else if (mode > 4.5 && mode < 5.5) {
        if (atan(abs(v_loc.x), v_loc.y) > pc.a.x) discard;
    } else if (mode > 5.5 && mode < 6.5) {
        vec2 d = v_loc - pc.a.yz;
        float cs = cos(pc.a.x), sn = sin(pc.a.x);
        vec2 l = vec2(cs * d.x + sn * d.y, -sn * d.x + cs * d.y);
        if (l.x >= -50.0 && l.x <= 0.0 && l.y >= -120.0 && l.y <= 0.0) discard;
    }
    if (c.a < 0.004) discard;
    float al = min(c.a, 1.0);
    vec3 rgb = min(c.rgb, vec3(1.0));
    if (pc.o.x > 0.5) rgb = srgb_decode(rgb);
    o = vec4(rgb * al, mode > 3.5 && mode < 4.5 ? 0.0 : al);
}

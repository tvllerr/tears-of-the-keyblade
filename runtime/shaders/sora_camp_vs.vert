#version 450
// Sora in TotK (s320 menu A1): KH2's pause-menu quads (runtime/sora_camp_win.c), Sora in BotW's sora_hud.c
// CAMP_VERT_SRC: the vertices come in target NDC (made on the CPU), with the sheet uv (0..1), the KH2 colour (0x80 = 1.0,
// already divided) and the quad's UV repeat region (l, r, t, b in 0..1; r <= l / b <= t: no repeat on that axis).
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(location = 3) in vec4 wrap;
layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_col;
layout(location = 2) flat out vec4 v_wrap;

void main() {
    v_uv = uv;
    v_col = col;
    v_wrap = wrap;
    gl_Position = vec4(pos, 0.0, 1.0);
}

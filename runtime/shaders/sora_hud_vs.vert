#version 450
// Sora in TotK: KH2's HUD (runtime/sora_hud_win.c), Sora in BotW's sora_hud.c vertex shader: the vertices come in
// target NDC (made on the CPU), with the sheet uv, the KH2 colour (0x80 = 1.0, already divided) and the HUD-local
// position (HUD units around the portrait's centre) that the fragment shader's clips test.
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(location = 3) in vec2 loc;
layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_col;
layout(location = 2) out vec2 v_loc;

void main() {
    v_uv = uv;
    v_col = col;
    v_loc = loc;
    gl_Position = vec4(pos, 0.0, 1.0);
}

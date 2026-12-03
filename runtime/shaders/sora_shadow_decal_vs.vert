#version 450
// Sora in TotK: his drop shadow, pass 2 (runtime/sora_draw_win.c). One triangle over the whole viewport (no vertex
// buffer); the scissor keeps it to the screen box of the shadow's volume, the fragment shader does the rest.
void main() {
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}

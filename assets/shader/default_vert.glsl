#ifdef GL_ES
precision mediump float;
#endif

attribute vec4 al_pos;
attribute vec4 al_color;
attribute vec2 al_texcoord;

uniform mat4 al_projview_matrix;

varying vec2 varying_texcoord;
varying vec4 varying_color;

void main() {
    varying_texcoord = al_texcoord;
    varying_color = al_color;
    gl_Position = al_projview_matrix * al_pos;
}

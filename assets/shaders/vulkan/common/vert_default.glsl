#version 450
layout(location = 0) in vec4 al_pos;
layout(location = 1) in vec4 al_color;
layout(location = 2) in vec2 al_texcoord;

layout(set = 0, binding = 0) uniform TransformUBO {
    mat4 al_projview_matrix;
};

layout(location = 0) out vec4 varying_color;
layout(location = 1) out vec2 varying_texcoord;

void main() {
    varying_color = al_color;
    varying_texcoord = al_texcoord;
    gl_Position = al_projview_matrix * al_pos;
}

#version 450
// Vulkan-compatible vertex shader

// Vertex inputs (must match vertex buffer attribute locations)
layout(location = 0) in vec4 al_pos;
layout(location = 1) in vec4 al_color;
layout(location = 2) in vec2 al_texcoord;

// Vertex outputs (must match fragment shader input locations)
layout(location = 0) out vec4 varying_in;
layout(location = 1) out vec2 varying_in_texcoord;

void main() {
    varying_in = al_color;
    varying_in_texcoord = al_texcoord;
    gl_Position = al_pos;
}

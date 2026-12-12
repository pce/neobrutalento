#version 330 core
in vec2 fragTexCoord;
out vec4 color;

uniform sampler2D videoTexture;
uniform float time;

void main() {
    float glitchAmount = sin(time * 2.0) * 0.01;
    vec4 r = texture(videoTexture, fragTexCoord + vec2(glitchAmount, 0.0));
    vec4 g = texture(videoTexture, fragTexCoord);
    vec4 b = texture(videoTexture, fragTexCoord - vec2(glitchAmount, 0.0));

    color = vec4(r.r, g.g, b.b, 1.0);
}

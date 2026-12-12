#version 330 core
in vec2 fragTexCoord;
out vec4 color;

uniform sampler2D videoTexture;
uniform vec2 resolution;

void main() {
    vec2 tex_offset = 1.0 / resolution;

    float kernel[9] = float[](
            -1, -1, -1,
            -1, 8, -1,
            -1, -1, -1
        );

    vec3 sampleTex[9];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            sampleTex[i * 3 + j] = texture(videoTexture, fragTexCoord + vec2(tex_offset.x * (i - 1), tex_offset.y * (j - 1))).rgb;

    vec3 edgeColor = vec3(0.0);
    for (int i = 0; i < 9; i++)
        edgeColor += sampleTex[i] * kernel[i];

    color = vec4(edgeColor, 1.0);
}

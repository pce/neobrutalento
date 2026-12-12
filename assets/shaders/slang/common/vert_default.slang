// @tag: SHADER // VERTEX
// @title: vert_default.slang
// @desc: Default vertex shader for all platforms (Allegro 5 vertex attributes)
// @category: Rendering

[shader("vertex")]
struct VsOut {
    float4 pos : SV_Position;
    float4 color : COLOR0;
    float2 texcoord : TEXCOORD0;
};

VsOut vs_main(AllegroVsIn input) {
    VsOut out;
    out.pos = input.al_pos;
    out.color = input.al_color;
    out.texcoord = input.al_texcoord;
    return out;
}

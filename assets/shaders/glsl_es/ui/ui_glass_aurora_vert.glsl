#version 450
layout(row_major) uniform;
layout(row_major) buffer;

#line 13441 0
struct GlobalParams_0
{
    mat4x4 al_projview_matrix_0;
    vec4 glass_tint_0;
    vec4 aurora_top_color_0;
    vec4 aurora_bottom_color_0;
    float time_sec_0;
    float curvature_0;
    float refraction_uv_0;
    float fresnel_power_0;
    float fresnel_strength_0;
    float aurora_intensity_0;
    float aurora_speed_0;
    float panel_alpha_0;
    int band_count_0;
    int has_panel_tex_0;
    int has_backdrop_tex_0;
    int focused_boost_0;
};


#line 13441
layout(binding = 3)
layout(std140) uniform block_GlobalParams_0
{
    mat4x4 al_projview_matrix_0;
    vec4 glass_tint_0;
    vec4 aurora_top_color_0;
    vec4 aurora_bottom_color_0;
    float time_sec_0;
    float curvature_0;
    float refraction_uv_0;
    float fresnel_power_0;
    float fresnel_strength_0;
    float aurora_intensity_0;
    float aurora_speed_0;
    float panel_alpha_0;
    int band_count_0;
    int has_panel_tex_0;
    int has_backdrop_tex_0;
    int focused_boost_0;
}globalParams_0;

#line 14402
vec2 saturate_0(vec2 x_0)
{

#line 14410
    return clamp(x_0, vec2(0.0), vec2(1.0));
}


#line 15 1
layout(location = 0)
out vec4 entryPointParam_vs_main_color_0;


#line 15
layout(location = 1)
out vec2 entryPointParam_vs_main_uv_0;


#line 15
layout(location = 2)
out vec2 entryPointParam_vs_main_screen_uv_0;


#line 15
layout(location = 0)
in vec4 input_al_pos_0;


#line 15
layout(location = 1)
in vec4 input_al_color_0;


#line 15
layout(location = 2)
in vec2 input_al_texcoord_0;


#line 11
struct VsOut_0
{
    vec4 position_0;
    vec4 color_0;
    vec2 uv_0;
    vec2 screen_uv_0;
};


#line 77
void main()
{

#line 78
    vec4 pos_0 = input_al_pos_0;
    float centered_x_0 = (input_al_texcoord_0.x - 0.5) * 2.0;
    pos_0[2] = pos_0[2] - centered_x_0 * centered_x_0 * globalParams_0.curvature_0;

    VsOut_0 out_0;
    vec4 _S1 = (((pos_0) * (globalParams_0.al_projview_matrix_0)));

#line 83
    out_0.position_0 = _S1;
    out_0.color_0 = input_al_color_0;
    out_0.uv_0 = input_al_texcoord_0;



    out_0.screen_uv_0 = saturate_0(_S1.xy / max(0.00009999999747379, _S1.w) * 0.5 + 0.5);
    VsOut_0 _S2 = out_0;

#line 90
    gl_Position = out_0.position_0;

#line 90
    entryPointParam_vs_main_color_0 = _S2.color_0;

#line 90
    entryPointParam_vs_main_uv_0 = _S2.uv_0;

#line 90
    entryPointParam_vs_main_screen_uv_0 = _S2.screen_uv_0;

#line 90
    return;
}


#version 450
#extension GL_EXT_control_flow_attributes : require
layout(row_major) uniform;
layout(row_major) buffer;

#line 23 0
layout(binding = 2)
uniform sampler2D gPanelTex_0;


#line 22
layout(binding = 1)
uniform sampler2D gSceneBackdrop_0;


#line 90 1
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


#line 90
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

#line 14387 2
float saturate_0(float x_0)
{

#line 14395
    return clamp(x_0, 0.0, 1.0);
}


#line 45 0
float hash21_0(vec2 p_0)
{

#line 46
    vec2 _S1 = fract(p_0 * vec2(123.339996337890625, 456.209991455078125));
    vec2 _S2 = _S1 + dot(_S1, _S1 + 45.31999969482421875);
    return fract(_S2.x * _S2.y);
}

float vnoise2_0(vec2 p_1)
{

#line 52
    vec2 i_0 = floor(p_1);
    vec2 f_0 = fract(p_1);
    vec2 u_0 = f_0 * f_0 * (3.0 - 2.0 * f_0);

#line 61
    float _S3 = u_0.x;

#line 61
    return mix(mix(hash21_0(i_0), hash21_0(i_0 + vec2(1.0, 0.0)), _S3), mix(hash21_0(i_0 + vec2(0.0, 1.0)), hash21_0(i_0 + vec2(1.0, 1.0)), _S3), u_0.y);
}

float fbm_aurora_0(vec2 p_2)
{

#line 64
    int i_1 = 0;

#line 64
    float amp_0 = 0.5;

#line 64
    vec2 _S4 = p_2;

#line 64
    float sum_0 = 0.0;



    [[unroll]]
    for(;;)
    {

#line 68
        if(i_1 < 3)
        {
        }
        else
        {

#line 68
            break;
        }

#line 69
        float sum_1 = sum_0 + amp_0 * vnoise2_0(_S4);
        vec2 _S5 = _S4 * 2.02999997138977051;
        float amp_1 = amp_0 * 0.5;

#line 68
        i_1 = i_1 + 1;

#line 68
        amp_0 = amp_1;

#line 68
        _S4 = _S5;

#line 68
        sum_0 = sum_1;

#line 68
    }

#line 73
    return sum_0;
}


#line 73
layout(location = 0)
out vec4 entryPointParam_fs_main_0;


#line 73
layout(location = 0)
in vec4 input_color_0;


#line 73
layout(location = 1)
in vec2 input_uv_0;


#line 73
layout(location = 2)
in vec2 input_screen_uv_0;


#line 94
void main()
{
    float t_0 = globalParams_0.time_sec_0 * globalParams_0.aurora_speed_0;

#line 96
    vec4 panel_sample_0;



    if((globalParams_0.has_panel_tex_0) != 0)
    {

#line 100
        panel_sample_0 = (texture((gPanelTex_0), (input_uv_0)));

#line 100
    }
    else
    {

#line 100
        panel_sample_0 = vec4(1.0, 1.0, 1.0, 1.0);

#line 100
    }

#line 105
    float radial_0 = saturate_0(length((input_uv_0 - 0.5) * 2.0));

    float _S6 = input_uv_0.y;
    float _S7 = input_uv_0.x;
    vec2 wave_offset_0 = vec2(sin(_S6 * 10.0 + t_0 * 1.39999997615814209), cos(_S7 * 10.0 - t_0 * 1.10000002384185791)) * globalParams_0.refraction_uv_0;

    vec3 _S8 = globalParams_0.glass_tint_0.xyz * 0.25;

#line 111
    vec3 backdrop_rgb_0;
    if((globalParams_0.has_backdrop_tex_0) != 0)
    {

#line 112
        backdrop_rgb_0 = (texture((gSceneBackdrop_0), (clamp(input_screen_uv_0 + wave_offset_0, vec2(0.00100000004749745, 0.00100000004749745), vec2(0.99900001287460327, 0.99900001287460327))))).xyz;

#line 112
    }
    else
    {

#line 112
        backdrop_rgb_0 = _S8;

#line 112
    }

#line 117
    vec3 glass_base_0 = mix(backdrop_rgb_0, backdrop_rgb_0 * globalParams_0.glass_tint_0.xyz + globalParams_0.glass_tint_0.xyz * 0.11999999731779099, vec3(saturate_0(globalParams_0.glass_tint_0.w)));

#line 125
    int bands_0 = clamp(globalParams_0.band_count_0, 1, 6);

#line 125
    int i_2 = 0;

#line 125
    float aurora_acc_0 = 0.0;

    [[unroll]]
    for(;;)
    {

#line 127
        if(i_2 < 6)
        {
        }
        else
        {

#line 127
            break;
        }

#line 128
        if(i_2 >= bands_0)
        {

#line 128
            break;
        }

#line 129
        float fi_0 = float(i_2);



        float dist_0 = abs(_S6 - (mix(0.20000000298023224, 0.80000001192092896, (fi_0 + 0.5) / float(bands_0)) + (fbm_aurora_0(vec2(_S7 * 2.40000009536743164 + fi_0 * 1.89999997615814209, t_0 + fi_0 * 0.64999997615814209)) - 0.5) * 0.2800000011920929));


        float aurora_acc_1 = aurora_acc_0 + exp(- (dist_0 * dist_0) / 0.01400000043213367) * (0.77999997138977051 + 0.2199999988079071 * sin(t_0 * 2.20000004768371582 + fi_0 * 1.70000004768371582));

#line 127
        i_2 = i_2 + 1;

#line 127
        aurora_acc_0 = aurora_acc_1;

#line 127
    }

#line 142
    vec3 with_aurora_0 = glass_base_0 + mix(globalParams_0.aurora_bottom_color_0.xyz, globalParams_0.aurora_top_color_0.xyz, vec3(saturate_0(_S6))) * (saturate_0(aurora_acc_0 / float(bands_0) * 1.64999997615814209) * (smoothstep(0.0, 0.14000000059604645, _S6) * smoothstep(1.0, 0.86000001430511475, _S6)) * globalParams_0.aurora_intensity_0);


    float rim_0 = pow(saturate_0(radial_0), max(globalParams_0.fresnel_power_0, 0.5));
    if((globalParams_0.focused_boost_0) != 0)
    {

#line 146
        aurora_acc_0 = 1.45000004768371582;

#line 146
    }
    else
    {

#line 146
        aurora_acc_0 = 1.0;

#line 146
    }

#line 146
    entryPointParam_fs_main_0 = vec4(mix(with_aurora_0 * panel_sample_0.xyz, mix(globalParams_0.glass_tint_0.xyz, globalParams_0.aurora_top_color_0.xyz, vec3(0.34999999403953552)), vec3(saturate_0(rim_0 * (globalParams_0.fresnel_strength_0 * aurora_acc_0)))), saturate_0(panel_sample_0.w * globalParams_0.panel_alpha_0 * input_color_0.w));

#line 146
    return;
}


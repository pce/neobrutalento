shader_type canvas_item;
render_mode blend_mix, unshaded;

uniform sampler2D SCREEN_TEXTURE : hint_screen_texture, filter_linear_mipmap;
uniform sampler2D panel_mask : hint_default_white, filter_linear;

uniform vec4 glass_tint : source_color = vec4(0.55, 0.82, 1.0, 0.22);
uniform float refraction_strength : hint_range(0.0, 0.03) = 0.004;
uniform float glass_curvature_uv : hint_range(0.0, 0.15) = 0.03;

uniform int band_count : hint_range(1, 6) = 3;
uniform vec4 aurora_top : source_color = vec4(0.20, 0.95, 0.72, 1.0);
uniform vec4 aurora_bottom : source_color = vec4(0.32, 0.25, 0.95, 1.0);
uniform float aurora_speed : hint_range(0.0, 2.0) = 0.25;
uniform float aurora_strength : hint_range(0.0, 1.0) = 0.32;

uniform float rim_strength : hint_range(0.0, 1.5) = 0.55;
uniform float panel_opacity : hint_range(0.0, 1.0) = 0.90;

float hash21(vec2 p) {
	p = fract(p * vec2(123.34, 456.21));
	p += dot(p, p + 45.32);
	return fract(p.x * p.y);
}

float noise2d(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	vec2 u = f * f * (3.0 - 2.0 * f);
	return mix(
		mix(hash21(i), hash21(i + vec2(1.0, 0.0)), u.x),
		mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), u.x),
		u.y
	);
}

float fbm3(vec2 p) {
	float v = 0.0;
	float a = 0.5;
	for (int i = 0; i < 3; i++) {
		v += a * noise2d(p);
		p *= 2.02;
		a *= 0.5;
	}
	return v;
}

void fragment() {
	vec2 uv = UV;
	float t = TIME * aurora_speed;

	// Subtle inward bow on local UV only
	vec2 centered = (uv - 0.5) * 2.0;
	vec2 warped_uv = clamp(uv - centered * (dot(centered, centered) * glass_curvature_uv * 0.25), vec2(0.0), vec2(1.0));

	// Refract background behind panel without distorting foreground UI text
	vec2 refract_delta = vec2(sin(uv.y * 9.0 + t * 1.5), cos(uv.x * 9.0 - t * 1.2)) * refraction_strength;
	vec2 bg_uv = clamp(SCREEN_UV + refract_delta, vec2(0.001), vec2(0.999));
	vec3 bg_col = texture(SCREEN_TEXTURE, bg_uv).rgb;

	vec3 tinted_bg = mix(bg_col, bg_col * glass_tint.rgb + glass_tint.rgb * 0.10, clamp(glass_tint.a, 0.0, 1.0));

	// Aurora ribbons
	float bands_accum = 0.0;
	int count = clamp(band_count, 1, 6);
	for (int i = 0; i < count; i++) {
		float fi = float(i);
		float base_y = mix(0.22, 0.78, (fi + 0.5) / float(count));
		float ribbon_y = base_y + (fbm3(vec2(warped_uv.x * 2.5 + fi * 1.7, t + fi * 0.6)) - 0.5) * 0.26;
		float d = abs(warped_uv.y - ribbon_y);
		float band = exp(-(d * d) / 0.012);
		float shimmer = 0.80 + 0.20 * sin(t * 2.4 + fi * 1.9);
		bands_accum += band * shimmer;
	}
	bands_accum = clamp(bands_accum / float(count) * 1.6, 0.0, 1.0);

	float edge_fade = smoothstep(0.0, 0.15, uv.y) * smoothstep(1.0, 0.85, uv.y);
	vec3 aurora_col = mix(aurora_bottom.rgb, aurora_top.rgb, clamp(uv.y, 0.0, 1.0));
	vec3 combined = tinted_bg + aurora_col * (bands_accum * edge_fade * aurora_strength);

	// Soft edge highlight around panel border
	vec2 edge_dist = min(uv, 1.0 - uv);
	float border_prox = 1.0 - smoothstep(0.0, 0.08, min(edge_dist.x, edge_dist.y));
	combined = mix(combined, aurora_top.rgb, border_prox * rim_strength * 0.45);

	float mask_a = texture(panel_mask, uv).a;
	COLOR = vec4(combined, clamp(mask_a * panel_opacity, 0.0, 1.0));
}
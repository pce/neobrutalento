#include "cam.hpp"

void Camera::update(float dt) {
    // Smooth interpolation towards target
    pos_x += (target_x - pos_x) * 5.0f * dt;
    pos_y += (target_y - pos_y) * 5.0f * dt;
}

void Camera::set_target(float tx, float ty) {
    target_x = tx;
    target_y = ty;
}

void Camera::set_zoom(float z) {
    zoom = z;
}

void Camera::set_parallax(float factor, float ox, float oy) {
    parallax_factor = factor;
    parallax_offset_x = ox;
    parallax_offset_y = oy;
}

ALLEGRO_TRANSFORM& Camera::get_transform() {
    static ALLEGRO_TRANSFORM transform;
    al_identity_transform(&transform);
    return transform;
}

void Camera::apply_transform() {
    ALLEGRO_TRANSFORM& t = get_transform();
    al_translate_transform(&t, pos_x + parallax_offset_x, pos_y + parallax_offset_y);
    al_scale_transform(&t, zoom, zoom);
}

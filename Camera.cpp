#include "Camera.h"

void Camera::SetPosition(float new_x, float new_y) {
    x = new_x;
    y = new_y;
}

float Camera::GetPositionX() {
    return x;
}

float Camera::GetPositionY() {
    return y;
}

void Camera::SetZoom(float new_zoom) {
    zoom_factor = new_zoom;
}

float Camera::GetZoom() {
    return zoom_factor;
}
#pragma once

class Camera {
public:
    static void SetPosition(float x, float y);
    static float GetPositionX();
    static float GetPositionY();
    static void SetZoom(float zoom_factor);
    static float GetZoom();

private:
    static inline float x = 0.0f;
    static inline float y = 0.0f;
    static inline float zoom_factor = 1.0f;
};
#pragma once
#include <cmath>
#include "config.hpp"

struct Vec2 { float x = 0.0f, y = 0.0f; };

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    bool IsValid() const {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(z) &&
               std::fabs(x) < 10000.0f && std::fabs(y) < 10000.0f && std::fabs(z) < 10000.0f;
    }
};

struct Matrix4x4 {
    float m[16]{};

    static Matrix4x4 Multiply(const Matrix4x4& a, const Matrix4x4& b) {
        Matrix4x4 res{};
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                res.m[col * 4 + row] =
                    a.m[0 * 4 + row] * b.m[col * 4 + 0] +
                    a.m[1 * 4 + row] * b.m[col * 4 + 1] +
                    a.m[2 * 4 + row] * b.m[col * 4 + 2] +
                    a.m[3 * 4 + row] * b.m[col * 4 + 3];
            }
        }
        return res;
    }
};

struct Box2D { float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f; };

namespace EspMath {
    inline bool WorldToScreen(const Vec3& world, const Matrix4x4& vp, float sw, float sh, Vec2& out) {
        if (!world.IsValid() || sw <= 0.0f || sh <= 0.0f) return false;

        const float clipX = vp.m[0] * world.x + vp.m[4] * world.y + vp.m[8]  * world.z + vp.m[12];
        const float clipY = vp.m[1] * world.x + vp.m[5] * world.y + vp.m[9]  * world.z + vp.m[13];
        const float clipW = vp.m[3] * world.x + vp.m[7] * world.y + vp.m[11] * world.z + vp.m[15];

        if (!std::isfinite(clipW) || clipW < 0.01f) return false;

        out.x = (sw * 0.5f) * (1.0f + (clipX / clipW));
        out.y = (sh * 0.5f) * (1.0f - (clipY / clipW));
        return std::isfinite(out.x) && std::isfinite(out.y);
    }

    inline bool ComputeBox(const Vec3& feet, const Matrix4x4& vp, float sw, float sh, Box2D& out) {
        Vec3 head{ feet.x, feet.y + Config::State::PlayerHeightMeters, feet.z };
        Vec2 sFeet{}, sHead{};
        if (!WorldToScreen(feet, vp, sw, sh, sFeet)) return false;
        if (!WorldToScreen(head, vp, sw, sh, sHead)) return false;

        const float h = sFeet.y - sHead.y;
        if (h <= 2.0f || h > sh * 2.0f) return false;

        const float w = h * Config::State::PlayerWidthRatio;
        out = { sHead.x - w * 0.5f, sHead.y, w, h };
        return true;
    }
}

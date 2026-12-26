#pragma once
// Lekkie typy matematyczne modułu (bez zależności od DirectXMath, żeby testy budowały się wszędzie).
// Konwencje: metry, sekundy, Y w górę. Macierze: row-major, wektory wierszowe (v * M) - identycznie jak
// DirectX::XMFLOAT4X4, więc Mat4 można kopiować memcpy do XMFLOAT4X4.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace eage::math
{
    constexpr float kPi = 3.14159265358979f;
    constexpr float kDeg2Rad = kPi / 180.0f;

    struct Vec3
    {
        float x = 0, y = 0, z = 0;
        constexpr Vec3() = default;
        constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
        constexpr Vec3 operator+(const Vec3& o) const { return { x + o.x, y + o.y, z + o.z }; }
        constexpr Vec3 operator-(const Vec3& o) const { return { x - o.x, y - o.y, z - o.z }; }
        constexpr Vec3 operator*(float s) const { return { x * s, y * s, z * s }; }
        constexpr Vec3 operator/(float s) const { return { x / s, y / s, z / s }; }
        constexpr Vec3 operator-() const { return { -x, -y, -z }; }
        Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
        Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
        Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
    };
    inline constexpr Vec3 operator*(float s, const Vec3& v) { return v * s; }
    inline constexpr float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    inline constexpr Vec3 Cross(const Vec3& a, const Vec3& b)
    {
        return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
    }
    inline float LengthSq(const Vec3& v) { return Dot(v, v); }
    inline float Length(const Vec3& v) { return std::sqrt(Dot(v, v)); }
    inline Vec3 Normalize(const Vec3& v, const Vec3& fallback = { 0, 0, 0 })
    {
        const float l = Length(v);
        return l > 1e-8f ? v / l : fallback;
    }
    inline Vec3 Lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }
    inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
    inline float Clamp(float v, float lo, float hi) { return std::min(std::max(v, lo), hi); }
    inline Vec3 Horizontal(const Vec3& v) { return { v.x, 0.0f, v.z }; }

    struct Quat
    {
        float x = 0, y = 0, z = 0, w = 1;
    };
    inline Quat QuatFromAxisAngle(const Vec3& axis, float rad)
    {
        const Vec3 a = Normalize(axis, { 0, 1, 0 });
        const float s = std::sin(rad * 0.5f);
        return { a.x * s, a.y * s, a.z * s, std::cos(rad * 0.5f) };
    }
    inline Quat Normalize(const Quat& q)
    {
        const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        return l > 1e-8f ? Quat{ q.x / l, q.y / l, q.z / l, q.w / l } : Quat{};
    }
    inline float Dot(const Quat& a, const Quat& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
    // Najkrótszy łuk, wynik znormalizowany (nlerp: tani i wystarczający przy gęstych kluczach).
    inline Quat Nlerp(const Quat& a, Quat b, float t)
    {
        if (Dot(a, b) < 0.0f) b = { -b.x, -b.y, -b.z, -b.w };
        return Normalize(Quat{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t,
                               a.w + (b.w - a.w) * t });
    }
    inline Vec3 Rotate(const Quat& q, const Vec3& v)
    {
        const Vec3 u{ q.x, q.y, q.z };
        const Vec3 t = Cross(u, v) * 2.0f;
        return v + t * q.w + Cross(u, t);
    }

    struct Mat4
    {
        float m[4][4] = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } };
    };
    inline Mat4 operator*(const Mat4& a, const Mat4& b) // najpierw a, potem b (wektory wierszowe)
    {
        Mat4 r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] +
                            a.m[i][3] * b.m[3][j];
        return r;
    }
    inline Mat4 ComposeTRS(const Vec3& t, const Quat& q, const Vec3& s)
    {
        const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
        const float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
        const float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
        Mat4 r;
        // macierz kolumnowa R_c wpisana transponowana (wektory wierszowe); wiersze skalowane przez s
        r.m[0][0] = (1 - 2 * (yy + zz)) * s.x; r.m[0][1] = (2 * (xy + wz)) * s.x;     r.m[0][2] = (2 * (xz - wy)) * s.x;     r.m[0][3] = 0;
        r.m[1][0] = (2 * (xy - wz)) * s.y;     r.m[1][1] = (1 - 2 * (xx + zz)) * s.y; r.m[1][2] = (2 * (yz + wx)) * s.y;     r.m[1][3] = 0;
        r.m[2][0] = (2 * (xz + wy)) * s.z;     r.m[2][1] = (2 * (yz - wx)) * s.z;     r.m[2][2] = (1 - 2 * (xx + yy)) * s.z; r.m[2][3] = 0;
        r.m[3][0] = t.x; r.m[3][1] = t.y; r.m[3][2] = t.z; r.m[3][3] = 1;
        return r;
    }
    inline Vec3 TransformPoint(const Vec3& p, const Mat4& M)
    {
        return { p.x * M.m[0][0] + p.y * M.m[1][0] + p.z * M.m[2][0] + M.m[3][0],
                 p.x * M.m[0][1] + p.y * M.m[1][1] + p.z * M.m[2][1] + M.m[3][1],
                 p.x * M.m[0][2] + p.y * M.m[1][2] + p.z * M.m[2][2] + M.m[3][2] };
    }
    // Odwrotność macierzy afinicznej (dolny wiersz 0,0,0,1).
    inline Mat4 InverseAffine(const Mat4& M)
    {
        const float a = M.m[0][0], b = M.m[0][1], c = M.m[0][2];
        const float d = M.m[1][0], e = M.m[1][1], f = M.m[1][2];
        const float g = M.m[2][0], h = M.m[2][1], i = M.m[2][2];
        const float A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
        const float det = a * A + b * B + c * C;
        const float inv = std::fabs(det) > 1e-12f ? 1.0f / det : 0.0f;
        Mat4 r;
        r.m[0][0] = A * inv; r.m[0][1] = -(b * i - c * h) * inv; r.m[0][2] = (b * f - c * e) * inv;
        r.m[1][0] = B * inv; r.m[1][1] = (a * i - c * g) * inv;  r.m[1][2] = -(a * f - c * d) * inv;
        r.m[2][0] = C * inv; r.m[2][1] = -(a * h - b * g) * inv; r.m[2][2] = (a * e - b * d) * inv;
        const Vec3 t{ M.m[3][0], M.m[3][1], M.m[3][2] };
        r.m[3][0] = -(t.x * r.m[0][0] + t.y * r.m[1][0] + t.z * r.m[2][0]);
        r.m[3][1] = -(t.x * r.m[0][1] + t.y * r.m[1][1] + t.z * r.m[2][1]);
        r.m[3][2] = -(t.x * r.m[0][2] + t.y * r.m[1][2] + t.z * r.m[2][2]);
        return r;
    }
}

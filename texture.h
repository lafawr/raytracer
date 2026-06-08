#pragma once

#include "color.h"
#include <cmath>
#include <algorithm>

// ---- Abstract base ----
class texture {
public:
    virtual ~texture() = default;
    virtual color value(double u, double v, const point3& p) const = 0;
};

// ---- Flat color ----
class solid_color : public texture {
public:
    explicit solid_color(const color& c) : albedo(c) {}
    solid_color(double r, double g, double b) : albedo(r, g, b) {}
    color value(double, double, const point3&) const override { return albedo; }
private:
    color albedo;
};

// ---- 3D space checkerboard ----
class checker_texture : public texture {
public:
    checker_texture(double scale,
                    std::shared_ptr<texture> even,
                    std::shared_ptr<texture> odd)
        : inv_scale(1.0 / scale), even(even), odd(odd) {}

    checker_texture(double scale, const color& c1, const color& c2)
        : checker_texture(scale,
                          std::make_shared<solid_color>(c1),
                          std::make_shared<solid_color>(c2)) {}

    color value(double u, double v, const point3& p) const override {
        int ix = static_cast<int>(std::floor(inv_scale * p.x()));
        int iy = static_cast<int>(std::floor(inv_scale * p.y()));
        int iz = static_cast<int>(std::floor(inv_scale * p.z()));
        return ((ix + iy + iz) % 2 == 0)
            ? even->value(u, v, p)
            : odd->value(u, v, p);
    }
private:
    double inv_scale;
    std::shared_ptr<texture> even, odd;
};

// ---- Perlin noise ----
class perlin {
public:
    perlin() {
        for (int i = 0; i < N; i++)
            ranvec[i] = unit_vector(vec3::random(-1, 1));
        gen_perm(perm_x);
        gen_perm(perm_y);
        gen_perm(perm_z);
    }

    double noise(const point3& p) const {
        double u = p.x() - std::floor(p.x());
        double v = p.y() - std::floor(p.y());
        double w = p.z() - std::floor(p.z());
        int i = static_cast<int>(std::floor(p.x()));
        int j = static_cast<int>(std::floor(p.y()));
        int k = static_cast<int>(std::floor(p.z()));
        vec3 c[2][2][2];
        for (int di = 0; di < 2; di++)
            for (int dj = 0; dj < 2; dj++)
                for (int dk = 0; dk < 2; dk++)
                    c[di][dj][dk] = ranvec[
                        perm_x[(i+di)&255] ^ perm_y[(j+dj)&255] ^ perm_z[(k+dk)&255]];
        return interp(c, u, v, w);
    }

    double turb(const point3& p, int depth = 7) const {
        double acc = 0, weight = 1;
        point3 tmp = p;
        for (int i = 0; i < depth; i++) {
            acc    += weight * noise(tmp);
            weight *= 0.5;
            tmp     = tmp * 2;
        }
        return std::fabs(acc);
    }

private:
    static constexpr int N = 256;
    vec3 ranvec[N];
    int  perm_x[N], perm_y[N], perm_z[N];

    static void gen_perm(int* p) {
        for (int i = 0; i < N; i++) p[i] = i;
        for (int i = N-1; i > 0; i--) std::swap(p[i], p[random_int(0, i)]);
    }

    static double interp(vec3 c[2][2][2], double u, double v, double w) {
        double uu = u*u*(3-2*u), vv = v*v*(3-2*v), ww = w*w*(3-2*w);
        double acc = 0;
        for (int i = 0; i < 2; i++)
            for (int j = 0; j < 2; j++)
                for (int k = 0; k < 2; k++) {
                    vec3 wv(u-i, v-j, w-k);
                    acc += (i*uu+(1-i)*(1-uu)) * (j*vv+(1-j)*(1-vv))
                         * (k*ww+(1-k)*(1-ww)) * dot(c[i][j][k], wv);
                }
        return acc;
    }
};

// ---- Marble — sine wave modulated by Perlin turbulence ----
class noise_texture : public texture {
public:
    explicit noise_texture(double scale = 4.0) : scale(scale) {}

    color value(double, double, const point3& p) const override {
        double t = 0.5 * (1 + std::sin(scale * p.z() + 10 * noise.turb(p)));
        return color(t, t, t);
    }
private:
    perlin noise;
    double scale;
};

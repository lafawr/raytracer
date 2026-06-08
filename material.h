#pragma once

#include "hittable.h"
#include "texture.h"

class material {
public:
    virtual ~material() = default;
    virtual bool scatter(const ray& r_in, const hit_record& rec,
                         color& attenuation, ray& scattered) const {
        return false;
    }
};

class lambertian : public material {
public:
    explicit lambertian(const color& albedo)
        : tex(std::make_shared<solid_color>(albedo)) {}
    explicit lambertian(std::shared_ptr<texture> tex) : tex(tex) {}

    bool scatter(const ray&, const hit_record& rec,
                 color& attenuation, ray& scattered) const override {
        auto dir = rec.normal + random_unit_vector();
        if (dir.near_zero()) dir = rec.normal;
        scattered   = ray(rec.p, dir);
        attenuation = tex->value(rec.u, rec.v, rec.p);
        return true;
    }
private:
    std::shared_ptr<texture> tex;
};

class metal : public material {
public:
    metal(const color& albedo, double fuzz)
        : albedo(albedo), fuzz(fuzz < 1.0 ? fuzz : 1.0) {}

    bool scatter(const ray& r_in, const hit_record& rec,
                 color& attenuation, ray& scattered) const override {
        vec3 reflected = reflect(unit_vector(r_in.direction()), rec.normal);
        reflected   = unit_vector(reflected) + fuzz * random_unit_vector();
        scattered   = ray(rec.p, reflected);
        attenuation = albedo;
        return dot(scattered.direction(), rec.normal) > 0;
    }
private:
    color  albedo;
    double fuzz;
};

class dielectric : public material {
public:
    explicit dielectric(double ior) : ior(ior) {}

    bool scatter(const ray& r_in, const hit_record& rec,
                 color& attenuation, ray& scattered) const override {
        attenuation      = color(1.0, 1.0, 1.0);
        double ri        = rec.front_face ? (1.0 / ior) : ior;
        vec3 unit_dir    = unit_vector(r_in.direction());
        double cos_theta = std::fmin(dot(-unit_dir, rec.normal), 1.0);
        double sin_theta = std::sqrt(1.0 - cos_theta*cos_theta);
        vec3 dir = (ri*sin_theta > 1.0 || schlick(cos_theta, ri) > random_double())
            ? reflect(unit_dir, rec.normal)
            : refract(unit_dir, rec.normal, ri);
        scattered = ray(rec.p, dir);
        return true;
    }
private:
    double ior;
    static double schlick(double cos, double ri) {
        double r0 = (1-ri)/(1+ri); r0 *= r0;
        return r0 + (1-r0)*std::pow(1-cos, 5);
    }
};

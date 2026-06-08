#pragma once

#include "hittable.h"
#include "material.h"
#include <memory>

class sphere : public hittable {
public:
    sphere(const point3& center, double radius, std::shared_ptr<material> mat)
        : center(center), radius(std::fmax(0.0, radius)), mat(mat) {}

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        vec3 oc = center - r.origin();
        double a = r.direction().length_squared();
        double h = dot(r.direction(), oc);
        double c = oc.length_squared() - radius*radius;
        double disc = h*h - a*c;

        if (disc < 0) return false;
        double sqrtd = std::sqrt(disc);
        double root  = (h - sqrtd) / a;
        if (!ray_t.surrounds(root)) {
            root = (h + sqrtd) / a;
            if (!ray_t.surrounds(root)) return false;
        }

        rec.t   = root;
        rec.p   = r.at(rec.t);
        vec3 on = (rec.p - center) / radius;
        rec.set_face_normal(r, on);
        get_uv(on, rec.u, rec.v);
        rec.mat = mat;
        return true;
    }

    aabb bounding_box() const override {
        return aabb(
            interval(center.x() - radius, center.x() + radius),
            interval(center.y() - radius, center.y() + radius),
            interval(center.z() - radius, center.z() + radius)
        );
    }

private:
    point3 center;
    double radius;
    std::shared_ptr<material> mat;

    static void get_uv(const point3& p, double& u, double& v) {
        double theta = std::acos(-p.y());
        double phi   = std::atan2(-p.z(), p.x()) + pi;
        u = phi   / (2 * pi);
        v = theta / pi;
    }
};

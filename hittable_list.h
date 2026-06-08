#pragma once

#include "hittable.h"
#include "aabb.h"
#include <memory>
#include <vector>

class hittable_list : public hittable {
public:
    std::vector<std::shared_ptr<hittable>> objects;

    hittable_list() {}
    explicit hittable_list(std::shared_ptr<hittable> obj) { add(obj); }

    void clear() { objects.clear(); }
    void add(std::shared_ptr<hittable> obj) {
        objects.push_back(obj);
        bbox = aabb_union(bbox, obj->bounding_box());
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        hit_record tmp;
        bool hit_any = false;
        double closest = ray_t.max;
        for (const auto& obj : objects) {
            if (obj->hit(r, interval(ray_t.min, closest), tmp)) {
                hit_any = true;
                closest = tmp.t;
                rec = tmp;
            }
        }
        return hit_any;
    }

    aabb bounding_box() const override { return bbox; }

private:
    aabb bbox;
};

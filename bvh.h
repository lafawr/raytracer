#pragma once

#include "hittable.h"
#include "hittable_list.h"
#include "aabb.h"
#include <algorithm>
#include <vector>

class bvh_node : public hittable {
public:
    explicit bvh_node(hittable_list list)
        : bvh_node(list.objects, 0, list.objects.size()) {}

    bvh_node(std::vector<std::shared_ptr<hittable>>& objs, size_t start, size_t end) {
        bbox = aabb();
        for (size_t i = start; i < end; i++)
            bbox = aabb_union(bbox, objs[i]->bounding_box());

        int axis = bbox.longest_axis();
        auto cmp = (axis == 0) ? cmp_x : (axis == 1) ? cmp_y : cmp_z;

        size_t span = end - start;
        if (span == 1) {
            left = right = objs[start];
        } else if (span == 2) {
            left  = objs[start];
            right = objs[start + 1];
        } else {
            std::sort(objs.begin() + start, objs.begin() + end, cmp);
            size_t mid = start + span / 2;
            left  = std::make_shared<bvh_node>(objs, start, mid);
            right = std::make_shared<bvh_node>(objs, mid,   end);
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        if (!bbox.hit(r, ray_t)) return false;
        bool hl = left->hit(r, ray_t, rec);
        bool hr = right->hit(r, interval(ray_t.min, hl ? rec.t : ray_t.max), rec);
        return hl || hr;
    }

    aabb bounding_box() const override { return bbox; }

private:
    std::shared_ptr<hittable> left, right;
    aabb bbox;

    static bool box_cmp(const std::shared_ptr<hittable>& a,
                        const std::shared_ptr<hittable>& b, int axis) {
        return a->bounding_box().axis(axis).min < b->bounding_box().axis(axis).min;
    }
    static bool cmp_x(const std::shared_ptr<hittable>& a, const std::shared_ptr<hittable>& b) { return box_cmp(a,b,0); }
    static bool cmp_y(const std::shared_ptr<hittable>& a, const std::shared_ptr<hittable>& b) { return box_cmp(a,b,1); }
    static bool cmp_z(const std::shared_ptr<hittable>& a, const std::shared_ptr<hittable>& b) { return box_cmp(a,b,2); }
};

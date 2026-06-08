#pragma once

#include "rtweekend.h"
#include "hittable.h"
#include "material.h"
#include "color.h"
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

class camera {
public:
    double aspect_ratio      = 16.0 / 9.0;
    int    image_width       = 800;
    int    samples_per_pixel = 100;
    int    max_depth         = 50;

    double vfov     = 90.0;
    point3 lookfrom = point3(0, 0,  0);
    point3 lookat   = point3(0, 0, -1);
    vec3   vup      = vec3(0, 1,  0);

    double defocus_angle = 0.0;
    double focus_dist    = 10.0;

    void render(const hittable& world, const std::string& filename) {
        init();

        int num_threads = std::max(1u, std::thread::hardware_concurrency());
        std::clog << "Rendering " << image_width << "x" << image_height
                  << " @ " << samples_per_pixel << " spp  "
                  << "(" << num_threads << " threads)\n";

        std::vector<color> buf(image_width * image_height);
        std::atomic<int>   next_row{0};
        std::atomic<int>   rows_done{0};

        auto worker = [&]() {
            int j;
            while ((j = next_row.fetch_add(1)) < image_height) {
                for (int i = 0; i < image_width; i++) {
                    color pixel(0, 0, 0);
                    for (int s = 0; s < samples_per_pixel; s++)
                        pixel += ray_color(get_ray(i, j), max_depth, world);
                    buf[j * image_width + i] = pixel_scale * pixel;
                }
                rows_done.fetch_add(1);
            }
        };

        std::vector<std::thread> threads;
        for (int t = 0; t < num_threads; t++)
            threads.emplace_back(worker);

        while (rows_done.load() < image_height) {
            int done = rows_done.load();
            std::clog << "\r[" << (100 * done / image_height) << "%] "
                      << done << " / " << image_height << " rows   " << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        for (auto& t : threads) t.join();
        std::clog << "\r[100%] Done.                          \n";

        std::ofstream out(filename);
        out << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        for (const auto& px : buf)
            write_color(out, px);
    }

private:
    int    image_height;
    double pixel_scale;
    point3 center;
    point3 pixel00;
    vec3   du, dv;
    vec3   u, v, w;
    vec3   defocus_u, defocus_v;

    void init() {
        image_height = std::max(1, static_cast<int>(image_width / aspect_ratio));
        pixel_scale  = 1.0 / samples_per_pixel;
        center       = lookfrom;

        double theta = degrees_to_radians(vfov);
        double h     = std::tan(theta / 2.0);
        double vp_h  = 2.0 * h * focus_dist;
        double vp_w  = vp_h * (static_cast<double>(image_width) / image_height);

        w = unit_vector(lookfrom - lookat);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        vec3 vp_u =  vp_w * u;
        vec3 vp_v = -vp_h * v;
        du = vp_u / image_width;
        dv = vp_v / image_height;

        auto vp_ul = center - focus_dist*w - vp_u/2 - vp_v/2;
        pixel00 = vp_ul + 0.5*(du + dv);

        double dr = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2.0));
        defocus_u = u * dr;
        defocus_v = v * dr;
    }

    ray get_ray(int i, int j) const {
        vec3 off    = vec3(random_double()-0.5, random_double()-0.5, 0);
        auto target = pixel00 + (i + off.x())*du + (j + off.y())*dv;
        auto origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
        return ray(origin, target - origin);
    }

    point3 defocus_disk_sample() const {
        auto p = random_in_unit_disk();
        return center + p[0]*defocus_u + p[1]*defocus_v;
    }

    color ray_color(const ray& r, int depth, const hittable& world) const {
        if (depth <= 0) return color(0, 0, 0);

        hit_record rec;
        if (world.hit(r, interval(0.001, infinity), rec)) {
            ray   scattered;
            color attenuation;
            if (rec.mat->scatter(r, rec, attenuation, scattered))
                return attenuation * ray_color(scattered, depth-1, world);
            return color(0, 0, 0);
        }

        vec3 dir = unit_vector(r.direction());
        double t = 0.5 * (dir.y() + 1.0);
        return (1.0-t)*color(1.0, 1.0, 1.0) + t*color(0.5, 0.7, 1.0);
    }
};

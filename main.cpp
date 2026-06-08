#include "rtweekend.h"
#include "camera.h"
#include "hittable_list.h"
#include "sphere.h"
#include "material.h"
#include "texture.h"
#include "bvh.h"

hittable_list build_scene() {
    hittable_list world;

    // Checker ground
    auto ground = std::make_shared<lambertian>(
        std::make_shared<checker_texture>(0.32, color(0.2, 0.2, 0.2), color(0.9, 0.9, 0.9)));
    world.add(std::make_shared<sphere>(point3(0, -1000, 0), 1000, ground));

    // Random small spheres
    for (int a = -11; a < 11; a++) {
        for (int b = -11; b < 11; b++) {
            double choose = random_double();
            point3 center(a + 0.9*random_double(), 0.2, b + 0.9*random_double());
            if ((center - point3(4, 0.2, 0)).length() <= 0.9) continue;

            std::shared_ptr<material> mat;
            if (choose < 0.75) {
                auto albedo = color::random() * color::random();
                mat = std::make_shared<lambertian>(albedo);
            } else if (choose < 0.90) {
                mat = std::make_shared<metal>(color::random(0.5, 1.0), random_double(0, 0.5));
            } else if (choose < 0.97) {
                mat = std::make_shared<dielectric>(1.5);
            } else {
                // Occasional marble mini-sphere
                mat = std::make_shared<lambertian>(
                    std::make_shared<noise_texture>(random_double(3.0, 8.0)));
            }
            world.add(std::make_shared<sphere>(center, 0.2, mat));
        }
    }

    // Hero: glass
    world.add(std::make_shared<sphere>(
        point3(0, 1, 0), 1.0, std::make_shared<dielectric>(1.5)));

    // Hero: marble
    world.add(std::make_shared<sphere>(
        point3(-4, 1, 0), 1.0,
        std::make_shared<lambertian>(std::make_shared<noise_texture>(4.0))));

    // Hero: polished metal
    world.add(std::make_shared<sphere>(
        point3(4, 1, 0), 1.0, std::make_shared<metal>(color(0.7, 0.6, 0.5), 0.0)));

    // Wrap everything in a BVH for fast traversal
    return hittable_list(std::make_shared<bvh_node>(world));
}

int main() {
    auto world = build_scene();

    camera cam;
    cam.aspect_ratio      = 16.0 / 9.0;
    cam.image_width       = 800;   // lower to 400 for a quick preview
    cam.samples_per_pixel = 100;   // lower to 20 for a quick preview
    cam.max_depth         = 50;

    cam.vfov     = 20.0;
    cam.lookfrom = point3(13, 2, 3);
    cam.lookat   = point3( 0, 0, 0);
    cam.vup      = vec3(0, 1, 0);

    cam.defocus_angle = 0.6;
    cam.focus_dist    = 10.0;

    cam.render(world, "output.ppm");
    return 0;
}

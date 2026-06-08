#pragma once

#include "vec3.h"
#include <algorithm>
#include <iostream>

using color = vec3;

inline double linear_to_gamma(double x) {
    return x > 0.0 ? std::sqrt(x) : 0.0;
}

inline void write_color(std::ostream& out, const color& pixel) {
    double r = std::clamp(linear_to_gamma(pixel.x()), 0.0, 0.999);
    double g = std::clamp(linear_to_gamma(pixel.y()), 0.0, 0.999);
    double b = std::clamp(linear_to_gamma(pixel.z()), 0.0, 0.999);
    out << static_cast<int>(256*r) << ' '
        << static_cast<int>(256*g) << ' '
        << static_cast<int>(256*b) << '\n';
}

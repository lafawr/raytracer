#pragma once

#include "rtweekend.h"

class interval {
public:
    double min, max;

    interval() : min(+infinity), max(-infinity) {}
    interval(double min, double max) : min(min), max(max) {}

    double size()              const { return max - min; }
    bool   contains(double x)  const { return min <= x && x <= max; }
    bool   surrounds(double x) const { return min < x  && x < max;  }
    double clamp(double x)     const {
        if (x < min) return min;
        if (x > max) return max;
        return x;
    }
    interval expand(double delta) const {
        double pad = delta / 2.0;
        return interval(min - pad, max + pad);
    }
};

inline const interval interval_empty    = interval(+infinity, -infinity);
inline const interval interval_universe = interval(-infinity, +infinity);

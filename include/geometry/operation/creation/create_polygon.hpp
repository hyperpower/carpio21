#ifndef _GEO_CREATE_POLYGON_
#define _GEO_CREATE_POLYGON_

#include <cmath>

#include <geometry/objects/analytic/circle.hpp>
#include <geometry/objects/analytic/eclipse.hpp>
#include <geometry/objects/basic/box.hpp>
#include <geometry/objects/basic/polygon.hpp>

namespace carpio {

template<typename TYPE>
Polygon_<TYPE, 2> CreatePolygon(const Circle_<TYPE>& circle, const St& n) {
    ASSERT(n >= 3);
    ASSERT(!circle.empty());

    Polygon_<TYPE, 2> polygon;
    const double da = 2.0 * _PI_ / double(n);
    for (St i = 0; i < n; ++i) {
        const double a = double(i) * da;
        polygon.emplace_back(
                TYPE(double(circle.xc()) + double(circle.r()) * std::cos(a)),
                TYPE(double(circle.yc()) + double(circle.r()) * std::sin(a)));
    }
    return polygon;
}

template<typename TYPE>
Polygon_<TYPE, 2> CreatePolygon(
        const Point_<TYPE, 2>& center,
        const TYPE& r,
        const St& n) {
    return CreatePolygon(Circle_<TYPE>(center, r), n);
}

template<typename TYPE>
Polygon_<TYPE, 2> CreatePolygon(const Eclipse_<TYPE>& eclipse, const St& n) {
    ASSERT(n >= 3);
    ASSERT(!eclipse.empty());

    Polygon_<TYPE, 2> polygon;
    const double da = 2.0 * _PI_ / double(n);
    for (St i = 0; i < n; ++i) {
        const double angle = double(i) * da;
        polygon.emplace_back(
                TYPE(double(eclipse.xc()) + double(eclipse.a()) * std::cos(angle)),
                TYPE(double(eclipse.yc()) + double(eclipse.b()) * std::sin(angle)));
    }
    return polygon;
}

template<typename TYPE>
Polygon_<TYPE, 2> CreatePolygon(
        const Point_<TYPE, 2>& center,
        const TYPE& a,
        const TYPE& b,
        const St& n) {
    return CreatePolygon(Eclipse_<TYPE>(center, a, b), n);
}

template<typename TYPE>
Polygon_<TYPE, 2> CreatePolygon(const Box_<TYPE, 2>& box) {
    Polygon_<TYPE, 2> polygon;
    polygon.emplace_back(box.xmin(), box.ymin());
    polygon.emplace_back(box.xmax(), box.ymin());
    polygon.emplace_back(box.xmax(), box.ymax());
    polygon.emplace_back(box.xmin(), box.ymax());
    return polygon;
}

} // namespace carpio

#endif

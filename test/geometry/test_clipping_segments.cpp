#include "geometry/polygon-clip/clipping.hpp"
#include "gtest/gtest.h"

namespace {
using namespace carpio;
using Point = Point_<double, 2>;
using Kind = IntersectionType;

TEST(ClippingSegments, UsesHalfOpenEdges) {
    const Point a{0, 0}, b{4, 0}, c{1, 0}, d{1, 2};
    const auto cross = IntersectClippingSegments(a, b, Point{1, -2}, d);
    EXPECT_EQ(cross.type, Kind::X_INTERSECTION);
    EXPECT_EQ(cross.alpha, 0.25L);
    EXPECT_EQ(cross.beta, 0.5L);
    EXPECT_EQ(IntersectClippingSegments(a, b, c, d).type, Kind::T_INTERSECTION_P);
    EXPECT_EQ(IntersectClippingSegments(c, d, a, b).type, Kind::T_INTERSECTION_Q);
    EXPECT_EQ(IntersectClippingSegments(a, b, a, d).type, Kind::V_INTERSECTION);
    EXPECT_EQ(IntersectClippingSegments(a, b, d, c).type, Kind::NO_INTERSECTION);
    EXPECT_EQ(IntersectClippingSegments(b, c, c, d).type, Kind::NO_INTERSECTION);
    EXPECT_EQ(IntersectClippingSegments(c, c, a, b).type, Kind::NO_INTERSECTION);
    EXPECT_EQ(IntersectClippingSegments(a, b, c, c).type, Kind::NO_INTERSECTION);
}

TEST(ClippingSegments, UsesBothStartParametersForOverlaps) {
    const Point a{0, 0}, b{4, 0}, c{1, 0}, d{-1, 0};
    const auto cross = IntersectClippingSegments(a, b, c, d);
    EXPECT_EQ(cross.type, Kind::X_OVERLAP);
    EXPECT_EQ(cross.alpha, 0.25L);
    EXPECT_EQ(cross.beta, 0.5L);
    const auto onP = IntersectClippingSegments(a, b, c, b);
    EXPECT_EQ(onP.type, Kind::T_OVERLAP_P);
    EXPECT_EQ(onP.alpha, 0.25L);
    EXPECT_EQ(onP.beta, -1.L / 3.L);
    const auto onQ = IntersectClippingSegments(c, b, a, b);
    EXPECT_EQ(onQ.type, Kind::T_OVERLAP_Q);
    EXPECT_EQ(onQ.beta, 0.25L);
    EXPECT_EQ(IntersectClippingSegments(a, b, a, c).type, Kind::V_OVERLAP);
    EXPECT_EQ(IntersectClippingSegments(a, b, a, d).type, Kind::V_OVERLAP);
    EXPECT_EQ(IntersectClippingSegments(a, b, b, a).type, Kind::NO_INTERSECTION);
}

TEST(ClippingSegments, KeepsNearEndpointCrossingsDistinct) {
    const Point a{0, 0}, b{1, 0};
    EXPECT_EQ(IntersectClippingSegments(a, b, Point{1e-12, -1}, Point{1e-12, 1}).type,
              Kind::X_INTERSECTION);
    EXPECT_EQ(IntersectClippingSegments(a, b, Point{0, 1e-12}, Point{1, 1e-12}).type,
              Kind::NO_INTERSECTION);
}

TEST(ClippingSegments, AppliesToleranceOnlyToOutputRings) {
    using Clip = Clipping_<double>;
    Clip::PointChain ring;
    ring.set_close();
    for (const Point& p : {Point{0, 0}, Point{1, -1e-12}, Point{2, 0},
                           Point{2, 2}, Point{0, 2}}) {
        ring.push_back(p);
    }
    const Clip clip(Clip::Components{ring}, Clip::Components{});
    const auto simplified = clip.output(BoolOp::Union);
    const auto exact = clip.output(BoolOp::Union, 0.L);
    ASSERT_EQ(simplified.size(), 1u);
    ASSERT_EQ(exact.size(), 1u);
    EXPECT_EQ(simplified.front().size(), 4u);
    EXPECT_EQ(exact.front().size(), 5u);
}
} // namespace

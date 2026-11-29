#include "geometry/polygon-clip/clipping.hpp"
#include "gtest/gtest.h"

#include <vector>

namespace {

using carpio::AreaPointChain;
using carpio::BoolOp;
using carpio::Clipping_;
using PointChain = Clipping_<double>::PointChain;
using Point = PointChain::Point;

PointChain MakeRectangle(double x_min, double y_min, double x_max, double y_max) {
    return PointChain(std::vector<Point>{
        {x_min, y_min}, {x_max, y_min}, {x_max, y_max}, {x_min, y_max}
    }, true);
}

TEST(Clipping, IntersectsOverlappingRectangles) {
    const Clipping_<double> clipping(MakeRectangle(0, 0, 3, 3),
                                     MakeRectangle(1, 1, 4, 4));

    const auto result = clipping.output();

    ASSERT_EQ(result.size(), 1u);
    EXPECT_TRUE(result.front().closed());
    EXPECT_EQ(result.front().size(), 4u);
    EXPECT_DOUBLE_EQ(AreaPointChain(result.front()), 4.0);
}

TEST(Clipping, DisjointRectanglesHaveEmptyIntersection) {
    const Clipping_<double> clipping(MakeRectangle(0, 0, 1, 1),
                                     MakeRectangle(2, 0, 3, 1));

    EXPECT_TRUE(clipping.output(BoolOp::Intersection).empty());
}

TEST(Clipping, UnitesRectanglesAlongSharedEdge) {
    const Clipping_<double> clipping(MakeRectangle(0, 0, 2, 2),
                                     MakeRectangle(2, 0, 4, 2));

    const auto result = clipping.output(BoolOp::Union);

    ASSERT_EQ(result.size(), 1u);
    EXPECT_TRUE(result.front().closed());
    EXPECT_EQ(result.front().size(), 4u);
    EXPECT_DOUBLE_EQ(AreaPointChain(result.front()), 8.0);
}

}  // namespace

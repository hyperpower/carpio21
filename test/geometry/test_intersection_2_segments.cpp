#include "geometry/boolean/intersection_2_segments.hpp"
#include "gtest/gtest.h"

namespace {

using namespace carpio;
using Point = Point_<double, 2>;

template<typename T>
concept CanClassifyPointToSegment = requires(const T& value) {
    ClassifyPointToSegment(value, value, value);
};

static_assert(!IsNumber<bool>::value && !IsNumber<const volatile bool>::value);
static_assert(!Number<bool> && !Number<const bool&>);
static_assert(Number<const double&> && Number<const Rational_<int>&>);
static_assert(CanClassifyPointToSegment<int> && CanClassifyPointToSegment<double>);
static_assert(!CanClassifyPointToSegment<bool> && CanClassifyPointToSegment<Point>);
static_assert(!CanClassifyPointToSegment<std::string>);

TEST(Intersection2Segments, ClassifiesScalarAndSegmentOverloads) {
    EXPECT_EQ(ClassifyPointToSegment(3, 1, 4), _PS_OUT_START_);
    EXPECT_EQ(ClassifyPointToSegment(3, 1, 3), _PS_ON_START_);
    EXPECT_EQ(ClassifyPointToSegment(3, 1, 2), _PS_IN_);
    EXPECT_EQ(ClassifyPointToSegment(3, 1, 1), _PS_ON_END_);
    EXPECT_EQ(ClassifyPointToSegment(3, 1, 0), _PS_OUT_END_);
    const Segment_<double, 2> segment(Point{0, 0}, Point{2, 0});
    EXPECT_EQ(ClassifyPointToSegment(segment, Point{1, 0}), _PS_IN_);
}

TEST(Intersection2Segments, ChecksOrientationSignsAcrossDimensions) {
    EXPECT_EQ(OrientSign(2, 1), _NEGATIVE_);
    EXPECT_EQ(OrientSign(Point{0, 0}, Point{1, 0}, Point{0, 1}), _POSITIVE_);
    using Point3 = Point_<double, 3>;
    const Point3 a{0, 0, 0}, b{1, 0, 0}, c{0, 1, 0};
    EXPECT_EQ(OrientSign(a, b, c, Point3{1, 1, 0}), _ZERO_);
    EXPECT_EQ(OrientSign(a, b, c, Point3{0, 0, 1}), _NEGATIVE_);
}

TEST(Intersection2Segments, ClassifiesAndEvaluatesCrossingOnDemand) {
    const Point p1{0, 0}, p2{4, 4}, q1{0, 3}, q2{3, 0};
    const auto result = ClassifySegmentIntersection(p1, p2, q1, q2);
    const auto hit = EvaluateSegmentIntersection(
        std::get<SegmentCrossing>(result), p1, p2, q1, q2);
    EXPECT_EQ(hit.point, Point(1.5, 1.5));
    EXPECT_EQ(hit.alpha, 0.375L);
    EXPECT_EQ(hit.beta, 0.5L);

    const auto swapped = ClassifySegmentIntersection(q2, q1, p1, p2);
    const auto swappedHit = EvaluateSegmentIntersection(
        std::get<SegmentCrossing>(swapped), q2, q1, p1, p2);
    EXPECT_EQ(swappedHit.point, hit.point);
    EXPECT_EQ(swappedHit.alpha, 1 - hit.beta);
    EXPECT_EQ(swappedHit.beta, hit.alpha);
}

TEST(Intersection2Segments, ResolvesSmallAndNearParallelCrossings) {
    const Point p1{0, 0}, p2{1e-9, 1e-9}, q1{0, 1e-9}, q2{1e-9, 0};
    const auto smallCrossing = EvaluateSegmentIntersection(
        std::get<SegmentCrossing>(ClassifySegmentIntersection(p1, p2, q1, q2)),
        p1, p2, q1, q2);
    EXPECT_EQ(smallCrossing.point, Point(5e-10, 5e-10));

    const double n = 134217728.0;
    const Point a{0, 0}, b{2 * n, 2 * (n + 1)}, c{1, 1}, d{2 * n - 1, 2 * n + 1};
    const auto nearParallel = EvaluateSegmentIntersection(
        std::get<SegmentCrossing>(ClassifySegmentIntersection(a, b, c, d)),
        a, b, c, d);
    EXPECT_EQ(nearParallel.point, Point(n, n + 1));
    EXPECT_EQ(nearParallel.alpha, 0.5L);
    EXPECT_EQ(nearParallel.beta, 0.5L);
}

TEST(Intersection2Segments, IncludesTerminalContacts) {
    const Point p1{0, 0}, p2{4, 0}, q1{1, 2}, q2{1, 0};
    const auto contact = std::get<SegmentPointContact>(
        ClassifySegmentIntersection(p1, p2, q1, q2));
    EXPECT_FALSE(contact.collinear);
    EXPECT_EQ(contact.hit.onP, _PS_IN_);
    EXPECT_EQ(contact.hit.onQ, _PS_ON_END_);
    const auto hit = EvaluateSegmentIntersection(contact.hit, p1, p2, q1, q2);
    EXPECT_EQ(hit.point, q2);
    EXPECT_EQ(hit.alpha, 0.25L);
    EXPECT_EQ(hit.beta, 1.L);

    const auto shared = std::get<SegmentPointContact>(
        ClassifySegmentIntersection(p1, p2, p2, Point{5, 0}));
    EXPECT_TRUE(shared.collinear);
    EXPECT_EQ(shared.hit.onP, _PS_ON_END_);
    EXPECT_EQ(shared.hit.onQ, _PS_ON_START_);
}

TEST(Intersection2Segments, PreservesBothOverlapEndsInFirstSegmentOrder) {
    const Point p1{4, 0}, p2{0, 0}, q1{1, 0}, q2{3, 0};
    const auto overlap = std::get<SegmentOverlap>(
        ClassifySegmentIntersection(p1, p2, q1, q2));
    const auto first = EvaluateSegmentIntersection(overlap.first, p1, p2, q1, q2);
    const auto last = EvaluateSegmentIntersection(overlap.last, p1, p2, q1, q2);
    EXPECT_EQ(first.point, q2);
    EXPECT_EQ(last.point, q1);
    EXPECT_EQ(first.alpha, 0.25L);
    EXPECT_EQ(last.alpha, 0.75L);
    EXPECT_EQ(first.beta, 1.L);
    EXPECT_EQ(last.beta, 0.L);

    const auto same = std::get<SegmentOverlap>(ClassifySegmentIntersection(p1, p2, p2, p1));
    EXPECT_EQ(same.first.onP, _PS_ON_START_);
    EXPECT_EQ(same.first.onQ, _PS_ON_END_);
    EXPECT_EQ(same.last.onP, _PS_ON_END_);
    EXPECT_EQ(same.last.onQ, _PS_ON_START_);
}

TEST(Intersection2Segments, HandlesDegenerateSegmentsAndMisses) {
    const Point origin{0, 0}, inside{1, 1}, end{2, 2}, offLine{1, 0};
    const auto contact = std::get<SegmentPointContact>(
        ClassifySegmentIntersection(origin, end, inside, inside));
    EXPECT_EQ(contact.hit.onP, _PS_IN_);
    EXPECT_EQ(contact.hit.onQ, _PS_DEGENERATE_);
    const auto hit = EvaluateSegmentIntersection(contact.hit, origin, end, inside, inside);
    EXPECT_EQ(hit.point, inside);
    EXPECT_EQ(hit.alpha, 0.5L);
    EXPECT_EQ(hit.beta, 0.L);
    const auto same = std::get<SegmentPointContact>(
        ClassifySegmentIntersection(origin, origin, origin, origin));
    EXPECT_EQ(same.hit.onP, _PS_DEGENERATE_);
    EXPECT_EQ(same.hit.onQ, _PS_DEGENERATE_);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(
        ClassifySegmentIntersection(origin, end, offLine, offLine)));
    EXPECT_TRUE(std::holds_alternative<std::monostate>(
        ClassifySegmentIntersection(origin, end, Point{3, 3}, Point{4, 4})));
}

TEST(Intersection2Segments, ClassifiesDegeneratePositions) {
    const Point p{1, 1};
    EXPECT_EQ(ToPointToSegmentPosition(7), _PS_DEGENERATE_);
    EXPECT_EQ(ToString(_PS_DEGENERATE_), "DEGENERATE");
    EXPECT_EQ(ClassifyPointToSegment(1, 1, 1), _PS_DEGENERATE_);
    EXPECT_EQ(ClassifyPointToSegment(p, p, p), _PS_DEGENERATE_);
    EXPECT_EQ(ToString(ClassifySegmentIntersection(p, p, p, p)),
              "SegmentPointContact{hit={onP=Degenerate, onQ=Degenerate}, collinear=false}");
}

TEST(Intersection2Segments, ClassifiesKnownPointsOnSegment) {
    const Point a{4, 2}, b{0, 0}, middle{2, 1};
    EXPECT_EQ(ClassifyPointOnSegment(a, a, a), _PS_DEGENERATE_);
    EXPECT_EQ(ClassifyPointOnSegment(a, b, a), _PS_ON_START_);
    EXPECT_EQ(ClassifyPointOnSegment(a, b, b), _PS_ON_END_);
    EXPECT_EQ(ClassifyPointOnSegment(a, b, middle), _PS_IN_);
}

TEST(Intersection2Segments, ClassifiesDirectedSegmentsInBothDirections) {
    const Point a{0, 0};
    for (const Point& step : {Point{1, 0}, Point{0, 1}, Point{1, -1}}) {
        const Point b = step * 2.0;
        const Point before = step * -1.0;
        const Point after = step * 3.0;
        EXPECT_EQ(ClassifyPointToSegment(a, b, before), _PS_OUT_START_);
        EXPECT_EQ(ClassifyPointToSegment(a, b, step), _PS_IN_);
        EXPECT_EQ(ClassifyPointToSegment(a, b, after), _PS_OUT_END_);
        EXPECT_EQ(ClassifyPointToSegment(b, a, after), _PS_OUT_START_);
        EXPECT_EQ(ClassifyPointToSegment(b, a, b), _PS_ON_START_);
        EXPECT_EQ(ClassifyPointToSegment(b, a, step), _PS_IN_);
        EXPECT_EQ(ClassifyPointToSegment(b, a, a), _PS_ON_END_);
        EXPECT_EQ(ClassifyPointToSegment(b, a, before), _PS_OUT_END_);
    }
    const Point x{1, 0}, y{0, 1};
    EXPECT_EQ(ClassifyPointToSegment(a, x, y), _PS_LEFT_);
    EXPECT_EQ(ClassifyPointToSegment(x, a, y), _PS_RIGHT_);
    EXPECT_EQ(ClassifyPointToSegment(a, a, x), _PS_DEGENERATE_);
}

TEST(Intersection2Segments, RejectsOffSegmentHits) {
    const Point a{0, 0}, b{1, 1};
    for (auto pos : {_PS_LEFT_, _PS_RIGHT_, _PS_OUT_START_, _PS_OUT_END_}) {
        EXPECT_THROW(EvaluateSegmentIntersection(SegmentEndpointHit{pos, _PS_ON_START_},
                                                  a, b, a, b), std::invalid_argument);
        EXPECT_THROW(EvaluateSegmentIntersection(SegmentEndpointHit{_PS_ON_START_, pos},
                                                  a, b, a, b), std::invalid_argument);
    }
}

TEST(Intersection2Segments, EvaluatesClassificationDirectly) {
    const Point p1{4, 0}, p2{0, 0};
    const auto evaluate = [&](const Point& q1, const Point& q2) {
        const auto result = ClassifySegmentIntersection(p1, p2, q1, q2);
        return EvaluateSegmentIntersection(result, p1, p2, q1, q2);
    };

    const auto miss = evaluate({5, 0}, {6, 0});
    EXPECT_EQ(miss.point, Point(0, 0));
    EXPECT_EQ(miss.alpha, 0.L);
    EXPECT_EQ(miss.beta, 0.L);

    const auto crossing = evaluate({2, -1}, {2, 1});
    EXPECT_EQ(crossing.point, Point(2, 0));
    EXPECT_EQ(crossing.alpha, 0.5L);
    EXPECT_EQ(crossing.beta, 0.5L);

    const auto contact = evaluate({2, 0}, {2, 1});
    EXPECT_EQ(contact.point, Point(2, 0));
    EXPECT_EQ(contact.alpha, 0.5L);
    EXPECT_EQ(contact.beta, 0.L);

    const auto overlap = evaluate({1, 0}, {3, 0});
    EXPECT_EQ(overlap.point, Point(3, 0));
    EXPECT_EQ(overlap.alpha, 0.25L);
    EXPECT_EQ(overlap.beta, 1.L);
}

} // namespace

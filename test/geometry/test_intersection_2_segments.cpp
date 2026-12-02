#include "geometry/boolean/intersection_2_segments.hpp"
#include "gtest/gtest.h"

namespace {

using namespace carpio;
using Point = Point_<double, 2>;

TEST(Intersection2Segments, ClassifiesAndEvaluatesCrossingOnDemand) {
    const Point p1{0, 0}, p2{4, 4}, q1{0, 3}, q2{3, 0};
    const auto result = ClassifySegmentIntersection2(p1, p2, q1, q2);
    const auto hit = EvaluateSegmentIntersection2(
        std::get<SegmentCrossing>(result), p1, p2, q1, q2);
    EXPECT_EQ(hit.point, Point(1.5, 1.5));
    EXPECT_EQ(hit.alpha, 0.375L);
    EXPECT_EQ(hit.beta, 0.5L);

    const auto swapped = ClassifySegmentIntersection2(q2, q1, p1, p2);
    const auto swappedHit = EvaluateSegmentIntersection2(
        std::get<SegmentCrossing>(swapped), q2, q1, p1, p2);
    EXPECT_EQ(swappedHit.point, hit.point);
    EXPECT_EQ(swappedHit.alpha, 1 - hit.beta);
    EXPECT_EQ(swappedHit.beta, hit.alpha);
}

TEST(Intersection2Segments, ResolvesSmallAndNearParallelCrossings) {
    const Point p1{0, 0}, p2{1e-9, 1e-9}, q1{0, 1e-9}, q2{1e-9, 0};
    const auto smallCrossing = EvaluateSegmentIntersection2(
        std::get<SegmentCrossing>(ClassifySegmentIntersection2(p1, p2, q1, q2)),
        p1, p2, q1, q2);
    EXPECT_EQ(smallCrossing.point, Point(5e-10, 5e-10));

    const double n = 134217728.0;
    const Point a{0, 0}, b{2 * n, 2 * (n + 1)}, c{1, 1}, d{2 * n - 1, 2 * n + 1};
    const auto nearParallel = EvaluateSegmentIntersection2(
        std::get<SegmentCrossing>(ClassifySegmentIntersection2(a, b, c, d)),
        a, b, c, d);
    EXPECT_EQ(nearParallel.point, Point(n, n + 1));
    EXPECT_EQ(nearParallel.alpha, 0.5L);
    EXPECT_EQ(nearParallel.beta, 0.5L);
}

TEST(Intersection2Segments, IncludesTerminalContacts) {
    const Point p1{0, 0}, p2{4, 0}, q1{1, 2}, q2{1, 0};
    const auto contact = std::get<SegmentPointContact>(
        ClassifySegmentIntersection2(p1, p2, q1, q2));
    EXPECT_FALSE(contact.collinear);
    EXPECT_EQ(contact.hit.onP, SegmentPosition::Interior);
    EXPECT_EQ(contact.hit.onQ, SegmentPosition::End);
    const auto hit = EvaluateSegmentIntersection2(contact.hit, p1, p2, q1, q2);
    EXPECT_EQ(hit.point, q2);
    EXPECT_EQ(hit.alpha, 0.25L);
    EXPECT_EQ(hit.beta, 1.L);

    const auto shared = std::get<SegmentPointContact>(
        ClassifySegmentIntersection2(p1, p2, p2, Point{5, 0}));
    EXPECT_TRUE(shared.collinear);
    EXPECT_EQ(shared.hit.onP, SegmentPosition::End);
    EXPECT_EQ(shared.hit.onQ, SegmentPosition::Start);
}

TEST(Intersection2Segments, PreservesBothOverlapEndsInFirstSegmentOrder) {
    const Point p1{4, 0}, p2{0, 0}, q1{1, 0}, q2{3, 0};
    const auto overlap = std::get<SegmentOverlap>(
        ClassifySegmentIntersection2(p1, p2, q1, q2));
    const auto first = EvaluateSegmentIntersection2(overlap.first, p1, p2, q1, q2);
    const auto last = EvaluateSegmentIntersection2(overlap.last, p1, p2, q1, q2);
    EXPECT_EQ(first.point, q2);
    EXPECT_EQ(last.point, q1);
    EXPECT_EQ(first.alpha, 0.25L);
    EXPECT_EQ(last.alpha, 0.75L);
    EXPECT_EQ(first.beta, 1.L);
    EXPECT_EQ(last.beta, 0.L);

    const auto same = std::get<SegmentOverlap>(ClassifySegmentIntersection2(p1, p2, p2, p1));
    EXPECT_EQ(same.first.onP, SegmentPosition::Start);
    EXPECT_EQ(same.first.onQ, SegmentPosition::End);
    EXPECT_EQ(same.last.onP, SegmentPosition::End);
    EXPECT_EQ(same.last.onQ, SegmentPosition::Start);
}

TEST(Intersection2Segments, HandlesDegenerateSegmentsAndMisses) {
    const Point origin{0, 0}, inside{1, 1}, end{2, 2}, offLine{1, 0};
    const auto contact = std::get<SegmentPointContact>(
        ClassifySegmentIntersection2(origin, end, inside, inside));
    EXPECT_EQ(contact.hit.onP, SegmentPosition::Interior);
    EXPECT_EQ(contact.hit.onQ, SegmentPosition::Degenerate);
    const auto hit = EvaluateSegmentIntersection2(contact.hit, origin, end, inside, inside);
    EXPECT_EQ(hit.point, inside);
    EXPECT_EQ(hit.alpha, 0.5L);
    EXPECT_EQ(hit.beta, 0.L);
    const auto same = std::get<SegmentPointContact>(
        ClassifySegmentIntersection2(origin, origin, origin, origin));
    EXPECT_EQ(same.hit.onP, SegmentPosition::Degenerate);
    EXPECT_EQ(same.hit.onQ, SegmentPosition::Degenerate);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(
        ClassifySegmentIntersection2(origin, end, offLine, offLine)));
    EXPECT_TRUE(std::holds_alternative<std::monostate>(
        ClassifySegmentIntersection2(origin, end, Point{3, 3}, Point{4, 4})));
}

TEST(Intersection2Segments, EvaluatesClassificationDirectly) {
    const Point p1{4, 0}, p2{0, 0};
    const auto evaluate = [&](const Point& q1, const Point& q2) {
        const auto result = ClassifySegmentIntersection2(p1, p2, q1, q2);
        return EvaluateSegmentIntersection2(result, p1, p2, q1, q2);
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

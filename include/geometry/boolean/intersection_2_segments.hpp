#ifndef _INTERSECTION_2_SEGMENTS_HPP_
#define _INTERSECTION_2_SEGMENTS_HPP_

#include "geometry/objects/basic/point.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <type_traits>
#include <variant>

namespace carpio {

enum class SegmentPosition { Start, Interior, End, Degenerate };

enum class SegmentEndpoint { PStart, PEnd, QStart, QEnd };

/** @brief A single intersection in the interior of both segments. */
struct SegmentCrossing {};

/** @brief An existing input endpoint shared by both segments. */
struct SegmentEndpointHit {
    SegmentEndpoint endpoint;
    SegmentPosition onP;
    SegmentPosition onQ;
};

/** @brief A single intersection at an input endpoint. */
struct SegmentPointContact {
    SegmentEndpointHit hit;
    bool collinear; ///< Both nondegenerate segments lie on the same line.
};

/** @brief A positive-length overlap ordered from the start of P towards its end. */
struct SegmentOverlap {
    SegmentEndpointHit first;
    SegmentEndpointHit last;
};

using SegmentIntersection2 = std::variant<
    std::monostate, SegmentCrossing, SegmentPointContact, SegmentOverlap>;

template<class TYPE>
struct EvaluatedSegmentHit2 {
    Point_<TYPE, 2> point;
    long double alpha;
    long double beta;
};

namespace detail {

template<class Point>
bool SegmentPointLess(const Point& a, const Point& b) {
    return a.x() < b.x() || (a.x() == b.x() && a.y() < b.y());
}

template<class Point>
SegmentPosition PositionOnSegment(const Point& a, const Point& b, const Point& hit) {
    if (a   == b) return SegmentPosition::Degenerate;
    if (hit == a) return SegmentPosition::Start;
    if (hit == b) return SegmentPosition::End;
    return SegmentPosition::Interior;
}

template<class Point>
long double EndpointParameter(const Point& a, const Point& b, const Point& hit,
                              SegmentPosition position) {
    if (position != SegmentPosition::Interior) {
        return position == SegmentPosition::End ? 1.L : 0.L;
    }
    const auto dx = static_cast<long double>(b.x()) - a.x();
    const auto dy = static_cast<long double>(b.y()) - a.y();
    if (std::abs(dx) >= std::abs(dy)) {
        return (static_cast<long double>(hit.x()) - a.x()) / dx;
    }
    return (static_cast<long double>(hit.y()) - a.y()) / dy;
}

template<class Point>
long double SegmentOrientationMagnitude(const Point& a, const Point& b, const Point& c) {
    using Expansion = ExpansionBase<long double>;
    const auto ax = static_cast<long double>(a.x()) - c.x();
    const auto ay = static_cast<long double>(a.y()) - c.y();
    const auto bx = static_cast<long double>(b.x()) - c.x();
    const auto by = static_cast<long double>(b.y()) - c.y();
    const auto axTail = Expansion::MinusTail(a.x(), c.x(), ax);
    const auto ayTail = Expansion::MinusTail(a.y(), c.y(), ay);
    const auto bxTail = Expansion::MinusTail(b.x(), c.x(), bx);
    const auto byTail = Expansion::MinusTail(b.y(), c.y(), by);
    const auto determinant = Expansion::TwoTwoDiff(ax, by, ay, bx)
        + Expansion::TwoTwoDiff(axTail, by, ayTail, bx)
        + Expansion::TwoTwoDiff(ax, byTail, ay, bxTail)
        + Expansion::TwoTwoDiff(axTail, byTail, ayTail, bxTail);
    return std::abs(determinant.estimate());
}

} // namespace detail

/** @brief Tests whether the closed bounding boxes of two planar segments overlap. */
template<class TYPE>
bool SegmentBoundsOverlap2(
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2) {
    return !(std::max(p1.x(), p2.x()) < std::min(q1.x(), q2.x())
          || std::max(q1.x(), q2.x()) < std::min(p1.x(), p2.x())
          || std::max(p1.y(), p2.y()) < std::min(q1.y(), q2.y())
          || std::max(q1.y(), q2.y()) < std::min(p1.y(), p2.y()));
}

/**
 * @brief Classifies the intersection of two closed planar segments.
 *
 * Inputs are finite floating-point coordinates. As with the underlying
 * predicates, intermediate products must stay in representable range.
 * The result stores endpoint identities without borrowing input storage.
 */
template<class TYPE>
SegmentIntersection2 ClassifySegmentIntersection2(
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2) {
    static_assert(std::is_floating_point_v<TYPE>, "Segment coordinates must be floating-point");
    if (!SegmentBoundsOverlap2(p1, p2, q1, q2)) {
        return std::monostate{};
    }

    using Point = Point_<TYPE, 2>;
    using WidePoint = Point_<long double, 2>;
    struct Endpoint {
        const Point* point;
        SegmentEndpoint id;
    };
    const Endpoint pStart{&p1, SegmentEndpoint::PStart};
    const Endpoint pEnd  {&p2, SegmentEndpoint::PEnd};
    const Endpoint qStart{&q1, SegmentEndpoint::QStart};
    const Endpoint qEnd  {&q2, SegmentEndpoint::QEnd};
    const auto makeHit = [&](Endpoint endpoint) {
        return SegmentEndpointHit{endpoint.id,
            detail::PositionOnSegment(p1, p2, *endpoint.point),
            detail::PositionOnSegment(q1, q2, *endpoint.point)};
    };
    const auto less = [](Endpoint a, Endpoint b) {
        return detail::SegmentPointLess(*a.point, *b.point);
    };
    const auto [pLow, pHigh] = std::minmax(pStart, pEnd, less);
    const auto [qLow, qHigh] = std::minmax(qStart, qEnd, less);

    const auto orientation = [](const Point& a, const Point& b, const Point& c) {
        return adaptive::orient2d(WidePoint(a).data(), WidePoint(b).data(),
                                  WidePoint(c).data());
    };
    const auto between = [&](Endpoint endpoint, Endpoint low, Endpoint high) {
        return !less(endpoint, low) && !less(high, endpoint);
    };
    if (p1 == p2) {
        if (between(pStart, qLow, qHigh) && orientation(q1, q2, p1) == 0) {
            return SegmentPointContact{makeHit(pStart), false};
        }
        return std::monostate{};
    }
    if (q1 == q2) {
        if (between(qStart, pLow, pHigh) && orientation(p1, p2, q1) == 0) {
            return SegmentPointContact{makeHit(qStart), false};
        }
        return std::monostate{};
    }

    const auto qStartSide = orientation(p1, p2, q1);
    const auto qEndSide   = orientation(p1, p2, q2);
    const auto pStartSide = orientation(q1, q2, p1);
    const auto pEndSide   = orientation(q1, q2, p2);
    if (qStartSide == 0 && qEndSide == 0 && pStartSide == 0 && pEndSide == 0) {
        auto first = std::max(pLow,  qLow,  less);
        auto last  = std::min(pHigh, qHigh, less);
        if (less(last, first)) return std::monostate{};
        if (*first.point == *last.point) return SegmentPointContact{makeHit(first), true};
        if (less(pEnd, pStart)) std::swap(first, last);
        return SegmentOverlap{makeHit(first), makeHit(last)};
    }

    const auto opposite = [](long double a, long double b) {
        return (a < 0 && b > 0) || (a > 0 && b < 0);
    };
    if (opposite(qStartSide, qEndSide) && opposite(pStartSide, pEndSide)) {
        return SegmentCrossing{};
    }
    if (pStartSide == 0 && between(pStart, qLow, qHigh)) {
        return SegmentPointContact{makeHit(pStart), false};
    }
    if (pEndSide == 0 && between(pEnd, qLow, qHigh)) {
        return SegmentPointContact{makeHit(pEnd), false};
    }
    if (qStartSide == 0 && between(qStart, pLow, pHigh)) {
        return SegmentPointContact{makeHit(qStart), false};
    }
    if (qEndSide == 0 && between(qEnd, pLow, pHigh)) {
        return SegmentPointContact{makeHit(qEnd), false};
    }
    return std::monostate{};
}

/**
 * @brief Evaluates a shared endpoint using the original ordered inputs.
 * @note A degenerate segment uses parameter zero.
 */
template<class TYPE>
EvaluatedSegmentHit2<TYPE> EvaluateSegmentIntersection2(
        const SegmentEndpointHit& hit,
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2) {
    const std::array endpoints{&p1, &p2, &q1, &q2};
    const auto& point = *endpoints.at(static_cast<std::size_t>(hit.endpoint));
    return {point, detail::EndpointParameter(p1, p2, point, hit.onP),
                   detail::EndpointParameter(q1, q2, point, hit.onQ)};
}

/** @brief Computes a proper crossing using the original ordered inputs. */
template<class TYPE>
EvaluatedSegmentHit2<TYPE> EvaluateSegmentIntersection2(
        SegmentCrossing,
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2) {
    const auto parameter = [](long double start, long double end) {
        if (!(start > 0 && end > 0) || !std::isfinite(start) || !std::isfinite(end)) {
            throw std::domain_error("Cannot evaluate proper segment crossing");
        }
        // The endpoints lie on opposite sides, so adding magnitudes avoids cancellation.
        const auto sum = start + end;
        if (std::isfinite(sum)) return start / sum;

        // Normalize only when the unscaled sum overflows.
        const auto scale = std::max(start, end);
        return (start / scale) / (start / scale + end / scale);
    };
    using detail::SegmentOrientationMagnitude;
    const auto alpha = parameter(SegmentOrientationMagnitude(q1, q2, p1),
                                 SegmentOrientationMagnitude(q1, q2, p2));
    const auto beta  = parameter(SegmentOrientationMagnitude(p1, p2, q1),
                                SegmentOrientationMagnitude(p1, p2, q2));
    return {Point_<TYPE, 2>(
                static_cast<TYPE>(std::lerp(static_cast<long double>(p1.x()),
                                            static_cast<long double>(p2.x()), alpha)),
                static_cast<TYPE>(std::lerp(static_cast<long double>(p1.y()),
                                            static_cast<long double>(p2.y()), alpha))),
            alpha, beta};
}

} // namespace carpio

#endif

#ifndef _INTERSECTION_2_SEGMENTS_HPP_
#define _INTERSECTION_2_SEGMENTS_HPP_

#include "geometry/objects/basic/point.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>

namespace carpio {

enum class SegmentPosition { Start, Interior, End, Degenerate };


/** @brief A single intersection in the interior of both segments. */
struct SegmentCrossing {};

/** @brief An existing input endpoint shared by both segments. */
struct SegmentEndpointHit {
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

/** @brief Describes the intersection classification and its stored data. */
inline std::string ToString(const SegmentIntersection2& intersection) {
    const auto positionName = [](SegmentPosition position) {
        switch (position) {
            case SegmentPosition::Start:      return "Start";
            case SegmentPosition::Interior:   return "Interior";
            case SegmentPosition::End:        return "End";
            case SegmentPosition::Degenerate: return "Degenerate";
        }
        return "Unknown";
    };
    const auto describeHit = [&](const SegmentEndpointHit& hit) {
        return std::string{"{onP="} + positionName(hit.onP)
            + ", onQ=" + positionName(hit.onQ) + "}";
    };

    if (std::holds_alternative<std::monostate>(intersection)) {
        return "NoIntersection";
    }
    if (std::holds_alternative<SegmentCrossing>(intersection)) {
        return "SegmentCrossing";
    }
    if (const auto* contact = std::get_if<SegmentPointContact>(&intersection)) {
        return "SegmentPointContact{hit=" + describeHit(contact->hit)
            + ", collinear=" + (contact->collinear ? "true" : "false") + "}";
    }
    const auto& overlap = std::get<SegmentOverlap>(intersection);
    return "SegmentOverlap{first=" + describeHit(overlap.first)
        + ", last=" + describeHit(overlap.last) + "}";
}

template<class TYPE>
struct EvaluatedSegmentHit2 {
    Point_<TYPE, 2> point;
    long double alpha;
    long double beta;
};

namespace detail {

template<class Point>
SegmentPosition PositionOnSegment(const Point& a, const Point& b, const Point& hit) {
    if (a   == b) return SegmentPosition::Degenerate;
    if (hit == a) return SegmentPosition::Start;
    if (hit == b) return SegmentPosition::End;
    return SegmentPosition::Interior;
}

template<class Point>
SegmentEndpointHit MakeSegmentEndpointHit(const Point& p1, const Point& p2,
                                          const Point& q1, const Point& q2,
                                          const Point& point) {
    return {PositionOnSegment(p1, p2, point), PositionOnSegment(q1, q2, point)};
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

inline long double SegmentCrossingParameter(long double startMagnitude, long double endMagnitude) {
    if (!(startMagnitude > 0 && endMagnitude > 0)
            || !std::isfinite(startMagnitude) || !std::isfinite(endMagnitude)) {
        throw std::domain_error("Cannot evaluate proper segment crossing");
    }
    // The endpoints lie on opposite sides, so adding magnitudes avoids cancellation.
    const auto sum = startMagnitude + endMagnitude;
    if (std::isfinite(sum)) return startMagnitude / sum;

    // Normalize only when the unscaled sum overflows.
    const auto scale = std::max(startMagnitude, endMagnitude);
    return (startMagnitude / scale) / (startMagnitude / scale + endMagnitude / scale);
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
 * The result stores positions on both segments without borrowing input storage.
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
    const auto [pLow, pHigh] = std::minmax(p1, p2, IsLess<TYPE, 2>);
    const auto [qLow, qHigh] = std::minmax(q1, q2, IsLess<TYPE, 2>);

    if (p1 == p2) {
        if (IsBetween(p1, qLow, qHigh, _cc_) && Orient(WidePoint(q1), WidePoint(q2), WidePoint(p1)) == 0) {
            return SegmentPointContact{detail::MakeSegmentEndpointHit(p1, p2, q1, q2, p1), false};
        }
        return std::monostate{};
    }
    if (q1 == q2) {
        if (IsBetween(q1, pLow, pHigh, _cc_) && Orient(WidePoint(p1), WidePoint(p2), WidePoint(q1)) == 0) {
            return SegmentPointContact{detail::MakeSegmentEndpointHit(p1, p2, q1, q2, q1), false};
        }
        return std::monostate{};
    }

    const auto qStartSide = Orient(WidePoint(p1), WidePoint(p2), WidePoint(q1));
    const auto qEndSide   = Orient(WidePoint(p1), WidePoint(p2), WidePoint(q2));
    const auto pStartSide = Orient(WidePoint(q1), WidePoint(q2), WidePoint(p1));
    const auto pEndSide   = Orient(WidePoint(q1), WidePoint(q2), WidePoint(p2));
    if (qStartSide == 0 && qEndSide == 0 && pStartSide == 0 && pEndSide == 0) {
        const auto& first = std::max(pLow, qLow, IsLess<TYPE, 2>);
        const auto& last = std::min(pHigh, qHigh, IsLess<TYPE, 2>);
        if (IsLess(last, first)) return std::monostate{};
        if (first == last) {
            return SegmentPointContact{detail::MakeSegmentEndpointHit(p1, p2, q1, q2, first), true};
        }
        auto overlap = SegmentOverlap{
            detail::MakeSegmentEndpointHit(p1, p2, q1, q2, first),
            detail::MakeSegmentEndpointHit(p1, p2, q1, q2, last)};
        if (IsLess(p2, p1)) {
            std::swap(overlap.first, overlap.last);
        }
        return overlap;
    }

    const auto opposite = [](long double a, long double b) {
        return (a < 0 && b > 0) || (a > 0 && b < 0);
    };
    if (opposite(qStartSide, qEndSide) && opposite(pStartSide, pEndSide)) {
        return SegmentCrossing{};
    }
    if (pStartSide == 0 && IsBetween(p1, qLow, qHigh, _cc_)) {
        return SegmentPointContact{detail::MakeSegmentEndpointHit(p1, p2, q1, q2, p1), false};
    }
    if (pEndSide   == 0 && IsBetween(p2, qLow, qHigh, _cc_)) {
        return SegmentPointContact{detail::MakeSegmentEndpointHit(p1, p2, q1, q2, p2), false};
    }
    if (qStartSide == 0 && IsBetween(q1, pLow, pHigh, _cc_)) {
        return SegmentPointContact{detail::MakeSegmentEndpointHit(p1, p2, q1, q2, q1), false};
    }
    if (qEndSide   == 0 && IsBetween(q2, pLow, pHigh, _cc_)) {
        return SegmentPointContact{detail::MakeSegmentEndpointHit(p1, p2, q1, q2, q2), false};
    }
    return std::monostate{};
}

/**
 * @brief Evaluates a shared endpoint using the original ordered inputs.
 * @note Prefer P when both segments supply the point. A degenerate segment
 * supplies its start point and uses parameter zero.
 */
template<class TYPE>
EvaluatedSegmentHit2<TYPE> EvaluateSegmentIntersection2(
        const SegmentEndpointHit& hit,
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2) {
    if (hit.onP == SegmentPosition::Interior && hit.onQ == SegmentPosition::Interior) {
        throw std::invalid_argument("An endpoint hit must identify an input endpoint");
    }
    const auto& point = hit.onP == SegmentPosition::Interior
        ? (hit.onQ == SegmentPosition::End ? q2 : q1)
        : (hit.onP == SegmentPosition::End ? p2 : p1);
    return {point, detail::EndpointParameter(p1, p2, point, hit.onP),
                   detail::EndpointParameter(q1, q2, point, hit.onQ)};
}

/** @brief Computes a proper crossing using the original ordered inputs. */
template<class TYPE>
EvaluatedSegmentHit2<TYPE> EvaluateSegmentIntersection2(
        SegmentCrossing,
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2) {
    using detail::SegmentCrossingParameter;
    using detail::SegmentOrientationMagnitude;
    const auto alpha = SegmentCrossingParameter(SegmentOrientationMagnitude(q1, q2, p1),
                                                SegmentOrientationMagnitude(q1, q2, p2));
    const auto beta  = SegmentCrossingParameter(SegmentOrientationMagnitude(p1, p2, q1),
                                                SegmentOrientationMagnitude(p1, p2, q2));
    return {Point_<TYPE, 2>(
                static_cast<TYPE>(std::lerp(static_cast<long double>(p1.x()),
                                            static_cast<long double>(p2.x()), alpha)),
                static_cast<TYPE>(std::lerp(static_cast<long double>(p1.y()),
                                            static_cast<long double>(p2.y()), alpha))),
            alpha, beta};
}

/**
 * @brief Evaluates one representative point using the original ordered inputs.
 *
 * A disjoint result returns the origin with both parameters set to zero.
 * An overlap returns its first endpoint in the direction of P.
 */
template<class TYPE>
EvaluatedSegmentHit2<TYPE> EvaluateSegmentIntersection2(
        const SegmentIntersection2& result,
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2) {
    if (const auto* crossing = std::get_if<SegmentCrossing>(&result)) {
        return EvaluateSegmentIntersection2(*crossing, p1, p2, q1, q2);
    }
    if (const auto* contact = std::get_if<SegmentPointContact>(&result)) {
        return EvaluateSegmentIntersection2(contact->hit, p1, p2, q1, q2);
    }
    if (const auto* overlap = std::get_if<SegmentOverlap>(&result)) {
        return EvaluateSegmentIntersection2(overlap->first, p1, p2, q1, q2);
    }
    return {Point_<TYPE, 2>(TYPE(0), TYPE(0)), 0.L, 0.L};
}

} // namespace carpio

#endif

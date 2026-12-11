#ifndef _CLIPPING_HPP_
#define _CLIPPING_HPP_

#include "geometry/boolean/boolean_base.hpp"
#include "clipping_define.hpp"
#include "clipping_polygon.hpp"

#include <cmath>
#include <iterator>
#include <list>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace carpio {

enum class IntersectionType {
    NO_INTERSECTION,
    X_INTERSECTION,
    T_INTERSECTION_Q,
    T_INTERSECTION_P,
    V_INTERSECTION,
    X_OVERLAP,
    T_OVERLAP_Q,
    T_OVERLAP_P,
    V_OVERLAP
};

constexpr const char* ToString(IntersectionType type) noexcept {
    switch (type) {
        case IntersectionType::NO_INTERSECTION:  return "NO_INTERSECTION";
        case IntersectionType::X_INTERSECTION:   return "X_INTERSECTION";
        case IntersectionType::T_INTERSECTION_Q: return "T_INTERSECTION_Q";
        case IntersectionType::T_INTERSECTION_P: return "T_INTERSECTION_P";
        case IntersectionType::V_INTERSECTION:   return "V_INTERSECTION";
        case IntersectionType::X_OVERLAP:        return "X_OVERLAP";
        case IntersectionType::T_OVERLAP_Q:      return "T_OVERLAP_Q";
        case IntersectionType::T_OVERLAP_P:      return "T_OVERLAP_P";
        case IntersectionType::V_OVERLAP:        return "V_OVERLAP";
    }
    return "UNKNOWN";
}

struct ClippingSegmentIntersection {
    IntersectionType type = IntersectionType::NO_INTERSECTION;
    long double alpha = 0;
    long double beta = 0;
};

/**
 * @brief Classifies intersections of directed segments for polygon clipping.
 *
 * Each segment includes its start and excludes its end for intersection events.
 * The next edge of a closed ring accounts for events at the excluded endpoint.
 */
template<class TYPE>
ClippingSegmentIntersection IntersectClippingSegments(
        const Point_<TYPE, 2>& p1, const Point_<TYPE, 2>& p2,
        const Point_<TYPE, 2>& q1, const Point_<TYPE, 2>& q2,
        long double tolerance = 1e-9L) {
    using Kind = IntersectionType;
    using Vector = Point_<long double, 2>;
    const Vector p(p1), q(q1);
    const Vector dp = Vector(p2) - p;
    const Vector dq = Vector(q2) - q;
    const Vector delta = q - p;
    const auto interior = [tolerance](long double t) {
        return t > tolerance && t < 1 - tolerance;
    };
    const auto atStart = [tolerance](long double t) {
        return std::abs(t) <= tolerance;
    };
    const auto pLength = Dot(dp, dp);
    const auto qLength = Dot(dq, dq);
    if (pLength == 0 || qLength == 0) {
        return {};
    }
    const auto denominator = Cross(dp, dq);
    if (std::abs(denominator) > tolerance) {
        const auto alpha = Cross(delta, dq) / denominator;
        const auto beta = Cross(delta, dp) / denominator;
        if (interior(alpha) && interior(beta)) return {Kind::X_INTERSECTION, alpha, beta};
        if (interior(alpha) && atStart(beta)) return {Kind::T_INTERSECTION_P, alpha, beta};
        if (atStart(alpha) && interior(beta)) return {Kind::T_INTERSECTION_Q, alpha, beta};
        if (atStart(alpha) && atStart(beta)) return {Kind::V_INTERSECTION, alpha, beta};
    } else if (std::abs(Cross(delta, dp)) <= tolerance
               && std::abs(Cross(delta, dq)) <= tolerance) {
        const auto alpha = Dot(delta, dp) / pLength;
        const auto beta = -Dot(delta, dq) / qLength;
        if (interior(alpha) && interior(beta)) return {Kind::X_OVERLAP, alpha, beta};
        if (interior(alpha)) return {Kind::T_OVERLAP_P, alpha, beta};
        if (interior(beta)) return {Kind::T_OVERLAP_Q, alpha, beta};
        if (atStart(alpha) && atStart(beta)) return {Kind::V_OVERLAP, alpha, beta};
    }
    return {};
}

/**
 * @brief Intersects or unions two sets of closed polygon rings.
 *
 * Nested rings use odd-even fill. Rings within each operand must be simple
 * and their boundaries must be disjoint. Output contains the individual rings.
 */
template<class TYPE>
class Clipping_ {
    static_assert(std::is_floating_point_v<TYPE>, "Clipping requires floating-point coordinates");
public:
    using Polygon    = ClippingPolygon_<TYPE>;
    using PointChain = typename Polygon::PointChain;
    using Components = std::vector<PointChain>;
protected:
    using Point = typename Polygon::Point;
    using Edge  = typename Polygon::Edge;
    using pNode = typename Polygon::pNode;
    using Rings = std::vector<Polygon>;
    using WidePoint = Point_<long double, 2>;
    static constexpr long double tolerance = 1e-9L;

    Components _first;
    Components _second;
public:
    Clipping_(const PointChain& first, const PointChain& second)
        : Clipping_(Components{first}, Components{second}) {
    }

    Clipping_(Components first, Components second)
        : _first(std::move(first)), _second(std::move(second)) {
    }

    Components output(BoolOp operation = BoolOp::Intersection) const {
        if (operation != BoolOp::Intersection && operation != BoolOp::Union) {
            throw std::invalid_argument("Clipping supports intersection and union");
        }
        auto first  = build(_first);
        auto second = build(_second);
        const bool unite = operation == BoolOp::Union;
        Components result;
        computeIntersections(first, second);
        labelIntersections(first);
        selectUncrossed(first, second, unite, result);
        auto firstCandidates  = markEntries(first, second, unite);
        auto secondCandidates = markEntries(second, first, unite);
        resolveCandidates(firstCandidates, secondCandidates, unite);
        selectUnswitched(first, second, unite, result);
        selectUnswitched(second, first, unite, result);
        trace(first, second, unite, result);
        return result;
    }

protected:
    enum class Side { Left, Right, Previous, Next };

    struct Candidates {
        std::unordered_map<pNode, Polygon*> split;
        std::unordered_set<pNode> crossing;
    };

    static Rings build(const Components& components) {
        Rings rings;
        rings.reserve(components.size());
        for (const auto& component : components) {
            if (!component.closed() && !component.empty()) {
                throw std::invalid_argument("Clipping requires closed point chains");
            }
            Polygon ring;
            pNode last = nullptr;
            for (const auto& point : component) {
                if (!last || last->p != point) {
                    last = ring.newVertex(point, true);
                }
            }
            if (ring.size() > 1 && last->p == ring.root()->p) {
                ring.removeVertex(last);
            }
            if (ring.size() >= 3) {
                rings.push_back(std::move(ring));
            }
        }
        return rings;
    }

    static void link(pNode first, pNode second) {
        first->neighbour = second;
        second->neighbour = first;
        first->intersection = true;
        second->intersection = true;
    }

    static Point interpolate(const Edge& edge, long double t) {
        const WidePoint start(edge.one->p);
        const WidePoint end(edge.two->p);
        return Point(static_cast<TYPE>(start.x() + t * (end.x() - start.x())),
                     static_cast<TYPE>(start.y() + t * (end.y() - start.y())));
    }

    static void computeIntersections(Rings& first, Rings& second) {
        computeIntersections(first, second, [](pNode, pNode) {});
    }

    // Report linked pairs in the edge-pair traversal order.
    template<class OnIntersection>
    static void computeIntersections(Rings& first, Rings& second, OnIntersection onIntersection) {
        computeIntersections(first, second, onIntersection,
                             [](const Edge&, const Edge&, const ClippingSegmentIntersection&) {});
    }

    // Report each edge-pair classification before updating the rings.
    template<class OnIntersection, class OnEdgePair>
    static void computeIntersections(Rings& first, 
                                     Rings& second,
                                     OnIntersection&& onIntersection, 
                                     OnEdgePair&& onEdgePair) {
        const auto linkIntersection = [&](pNode p, pNode q) {
            link(p, q);
            onIntersection(p, q);
        };
        using Kind = IntersectionType;
        #ifdef DEBUG_TRACE
        std::cout << "Computing intersections..." << std::endl;
        int PRingIndex = 0;
        int QRingIndex = 0;
        int PEdgeIndex = 0;
        int QEdgeIndex = 0;
        #endif
        for (auto& p : first) {
            #ifdef DEBUG_TRACE
            std::cout << "  Ring P" << PRingIndex++ << std::endl;
            PEdgeIndex = 0;
            #endif
            for (auto edgeP : p.edges(SOURCE)) {
                #ifdef DEBUG_TRACE
                std::cout << "    Edge P" << PEdgeIndex++ << std::endl;
                QRingIndex = 0;
                #endif
                for (auto& q : second) {
                    #ifdef DEBUG_TRACE
                    std::cout << "  Ring Q" << QRingIndex++ << std::endl;
                    QEdgeIndex = 0;
                    #endif
                    for (auto edgeQ : q.edges(SOURCE)) {
                        #ifdef DEBUG_TRACE
                        std::cout << "    Edge Q" << QEdgeIndex++ << std::endl;
                        #endif
                        const auto hit = IntersectClippingSegments(
                            edgeP.one->p, edgeP.two->p,
                            edgeQ.one->p, edgeQ.two->p, tolerance);
                        onEdgePair(std::as_const(edgeP), std::as_const(edgeQ), hit);
                        const auto alpha = static_cast<double>(hit.alpha);
                        const auto beta  = static_cast<double>(hit.beta);
                        switch (hit.type) {
                            case Kind::X_INTERSECTION: {
                                const auto point = interpolate(edgeP, hit.alpha);
                                linkIntersection(p.insertVertex(point, edgeP, alpha),
                                                 q.insertVertex(point, edgeQ, beta));
                                break;
                            }
                            case Kind::X_OVERLAP:
                                linkIntersection(edgeP.one, q.insertVertex(edgeP.one->p, edgeQ, beta));
                                linkIntersection(p.insertVertex(edgeQ.one->p, edgeP, alpha), edgeQ.one);
                                break;
                            case Kind::T_INTERSECTION_P:
                            case Kind::T_OVERLAP_P:
                                linkIntersection(p.insertVertex(edgeQ.one->p, edgeP, alpha), edgeQ.one);
                                break;
                            case Kind::T_INTERSECTION_Q:
                            case Kind::T_OVERLAP_Q:
                                linkIntersection(edgeP.one, q.insertVertex(edgeP.one->p, edgeQ, beta));
                                break;
                            case Kind::V_INTERSECTION:
                            case Kind::V_OVERLAP:
                                linkIntersection(edgeP.one, edgeQ.one);
                                break;
                            case Kind::NO_INTERSECTION:
                                break;
                        }
                    }
                }
            }
        }
    }

    static long double area(const Point& a, const Point& b, const Point& c) {
        return OrientSimple2D(WidePoint(a), WidePoint(b), WidePoint(c));
    }

    static Side relativeSide(pNode other, pNode current) {
        const auto before = current->prev;
        const auto after  = current->next;
        if (before->neighbour == other) return Side::Previous;
        if (after->neighbour  == other) return Side::Next;

        const auto incoming = area(other->p, before->p, current->p);
        const auto outgoing = area(other->p, current->p, after->p);
        if (area(before->p, current->p, after->p) > 0) {
            return incoming > 0 && outgoing > 0 ? Side::Left : Side::Right;
        }
        return incoming < 0 && outgoing < 0 ? Side::Right : Side::Left;
    }

    static IntersectionLabel classify(pNode vertex) {
        auto before_side = relativeSide(vertex->neighbour->prev, vertex);
        auto after_side  = relativeSide(vertex->neighbour->next, vertex);
        if (   (before_side == Side::Next     && after_side == Side::Previous)
            || (before_side == Side::Previous && after_side == Side::Next)) {
            return ON_ON;
        }
        if (after_side == Side::Next || after_side == Side::Previous) {
            std::swap(before_side, after_side);
        }
        if (before_side == Side::Next) {
            return after_side == Side::Right ? LEFT_ON : RIGHT_ON;
        }
        if (before_side == Side::Previous) {
            return after_side == Side::Right ? ON_LEFT : ON_RIGHT;
        }
        return before_side == after_side ? BOUNCING : CROSSING;
    }

    static void labelIntersections(Rings& rings) {
        for (auto& ring : rings) {
            for (auto vertex : ring.vertices(INTERSECTION)) {
                vertex->label = classify(vertex); 
            }
            for (auto start : ring.vertices(INTERSECTION)) {
                if (start->label != LEFT_ON && start->label != RIGHT_ON) 
                    continue;
                
                const bool startsLeft = start->label == LEFT_ON;
                auto end = start->next;
                while (end != start && end->label == ON_ON) {
                    end->label = NONE;
                    end = end->next;
                }
                if (end->label != ON_LEFT && end->label != ON_RIGHT) {
                    throw std::logic_error("Invalid overlap chain in clipping boundary");
                }
                const bool endsLeft    = (end->label == ON_LEFT);
                const bool changesSide = (startsLeft != endsLeft);
                const auto chainLabel  = changesSide ? DELAYED_CROSSING : DELAYED_BOUNCING;
                start->label = chainLabel;
                end->label   = chainLabel;
            }
            for (auto vertex : ring.vertices(INTERSECTION)) {
                vertex->neighbour->label = vertex->label;
            }
        }
    }

    static bool inside(const Point& point, 
                       const Rings& rings, 
                       const Polygon* skip = nullptr) {
        bool result = false;
        for (const auto& ring : rings) {
            if (&ring != skip && ring.pointInPoly(point)) result = !result;
        }
        return result;
    }

    static void appendRing(const PointChain& boundary, Components& result) {
        std::list<Point> points(boundary.begin(), boundary.end());
        bool changed = true;
        while (changed && points.size() >= 3) {
            changed = false;
            for (auto current = points.begin(); current != points.end();) {
                const auto before = current == points.begin() ? std::prev(points.end())
                                                              : std::prev(current);
                auto after = std::next(current);
                if (after == points.end()) after = points.begin();
                if (std::abs(area(*before, *current, *after)) <= tolerance) {
                    current = points.erase(current);
                    changed = true;
                    if (points.size() < 3) break;
                } else {
                    ++current;
                }
            }
        }
        if (points.size() >= 3) result.emplace_back(points, true);
    }

    static void selectUncrossed(const Rings& first, 
                                const Rings& second, 
                                bool unite,
                                Components& result) {
        for (const auto& ring : first) {
            if (!ring.noCrossingVertex(unite)) continue; // Skip rings with ordinary or delayed crossings (and bounces for union).
            if (ring.allOnOn()) { 
                for (const auto& other : second) {
                    if (!other.allOnOn()) continue; 
                    bool matches = false;
                    for (auto vertex : other.vertices()) {
                        if (vertex == ring.root()->neighbour) {
                            matches = true;
                            break;
                        }
                    }
                    if (matches) {
                        if (inside(ring.root()->p, first, &ring)
                            == inside(other.root()->p, second, &other)) {
                            appendRing(ring.polygon(), result);
                        }
                        break;
                    }
                }
            } else if (const auto point = ring.getNonIntersectionPoint();
                       point && inside(*point, second) != unite) {
                appendRing(ring.polygon(), result);
            }
        }
        for (const auto& ring : second) {
            if (!ring.noCrossingVertex(unite) || ring.allOnOn()) continue;
            if (const auto point = ring.getNonIntersectionPoint();
                point && inside(*point, first) != unite) {
                appendRing(ring.polygon(), result);
            }
        }
    }

    static void selectUnswitched(const Rings& rings, 
                                 const Rings& other,
                                 bool unite,
                                 Components& result) {
        for (const auto& ring : rings) {
            const auto crossing = ring.vertices(CROSSING_INTERSECTION);
            if (ring.noCrossingVertex(unite) || crossing.begin() != crossing.end()) continue;
            if (const auto point = ring.getNonIntersectionPoint();
                point && inside(*point, other) != unite) {
                appendRing(ring.polygon(), result);
            }
        }
    }

    static Candidates markEntries(Rings& rings, const Rings& other, bool unite) {
        Candidates candidates;
        for (auto& ring : rings) {
            if (ring.noCrossingVertex(unite)) continue;
            const auto start = ring.getNonIntersectionVertex();
            if (!start) throw std::logic_error("Clipping boundary has no entry/exit sample");

            auto status = inside(start->p, other) ? EXIT : ENTRY;
            bool firstInChain = true;
            for (auto vertex : ring.vertices(INTERSECTION, start)) {
                switch (vertex->label) {
                    case CROSSING:
                        vertex->enex = status;
                        status = Opposite(status);
                        break;
                    case BOUNCING:
                        if ((status == EXIT) != unite) candidates.split.emplace(vertex, &ring);
                        break;
                    case DELAYED_CROSSING:
                    case DELAYED_BOUNCING: {
                        const bool bouncing = vertex->label == DELAYED_BOUNCING;
                        vertex->enex = status;
                        const auto target = firstInChain ? EXIT : ENTRY;
                        if ((status == target) != unite) {
                            if (bouncing) candidates.crossing.insert(vertex);
                            else vertex->label = CROSSING;
                        }
                        if (bouncing || !firstInChain) status = Opposite(status);
                        firstInChain = !firstInChain;
                        break;
                    }
                    default:
                        break;
                }
            }
        }
        return candidates;
    }

    static void resolveCandidates(const Candidates& first, 
                                  const Candidates& second,
                                  bool unite) {
        for (const auto& [p, ringP] : first.split) {
            const auto q = p->neighbour;
            const auto partner = second.split.find(q);
            if (partner == second.split.end()) continue;

            const auto turnP = area(p->prev->p, p->p, p->next->p);
            const auto turnQ = area(q->prev->p, q->p, q->next->p);
            const auto newP = ringP->insertVertex(p->p, Edge(p, p->next), -1.0);
            const auto newQ = partner->second->insertVertex(q->p, Edge(q, q->next), -1.0);
            if (turnP * turnQ > 0) {
                link(p, newQ);
                link(q, newP);
            } else {
                link(newP, newQ);
            }
            p->enex = q->enex = unite ? ENTRY : EXIT;
            newP->enex = newQ->enex = Opposite(p->enex);
            p->label = q->label = newP->label = newQ->label = CROSSING;
        }
        for (auto p : first.crossing) {
            if (second.crossing.contains(p->neighbour)) {
                p->label = p->neighbour->label = CROSSING;
            }
        }
    }

    static void trace(const Rings& first, const Rings& second, bool unite, Components& result) {
        std::size_t limit = 0;
        for (const auto& ring : first) limit += ring.size();
        for (const auto& ring : second) limit += ring.size();

        std::unordered_set<pNode> visited;
        for (const auto& ring : first) {
            for (auto start : ring.vertices(CROSSING_INTERSECTION)) {
                if (visited.contains(start)) continue;
                PointChain boundary;
                boundary.set_close();
                auto current = start;
                auto remaining = 2 * limit;
                do {
                    visited.insert(current);
                    const auto target = Opposite(current->enex);
                    if (target == NEITHER) throw std::logic_error("Missing clipping entry/exit label");
                    const bool forward = (target == EXIT) != unite;
                    do {
                        if (remaining == 0) throw std::logic_error("Clipping boundary did not close");
                        --remaining;
                        current = forward ? current->next : current->prev;
                        visited.insert(current);
                        boundary.push_back(current->p);
                    } while (current != start && current->enex != target);

                    if (current != start) {
                        current = current->neighbour;
                        if (!current) throw std::logic_error("Missing paired clipping vertex");
                    }
                } while (current != start);
                appendRing(boundary, result);
            }
        }
    }
};

}

#endif

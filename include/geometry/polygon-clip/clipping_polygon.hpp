#ifndef _CLIPPING_POLYGON_HPP_
#define _CLIPPING_POLYGON_HPP_

#include "geometry/objects/basic/polygon.hpp"
#include "clipping_edge.hpp"

#include <algorithm>
#include <list>
#include <optional>
#include <stdexcept>
#include <utility>

namespace carpio {

/**
 * @brief Owns a circular polygon boundary and its clipping nodes.
 *
 * Node handles remain valid until their node is removed.
 */
template<class TYPE>
class ClippingPolygon_ {
public:
    using Base = Polygon_<TYPE, 2>;
    using Point = typename Base::Point;
    using PointChain = typename Base::PointChain;
    using Node = ClippingNode_<TYPE>;
    using pNode = typename Node::pNode;
    using Edge = ClippingEdge_<TYPE>;
    using NodeIterator = ClippingNodeIterator_<TYPE>;
    using EdgeIterator = ClippingEdgeIterator_<TYPE>;
    
    

    ClippingPolygon_() = default;

    explicit ClippingPolygon_(const PointChain& points) {
        for (const auto& point : points) {
            newVertex(point, true);
        }
    }

    ClippingPolygon_(const ClippingPolygon_&) = delete;
    ClippingPolygon_& operator=(const ClippingPolygon_&) = delete;

    ClippingPolygon_(ClippingPolygon_&& other) noexcept {
        swap(other);
    }

    ClippingPolygon_& operator=(ClippingPolygon_&& other) noexcept {
        if (this != &other) {
            clear();
            swap(other);
        }
        return *this;
    }

    ~ClippingPolygon_() {
        clear();
    }

    pNode root() const {
        return _root;
    }

    /** @brief Returns the current boundary as a plain polygon. */
    Base polygon() const {
        Base result;
        for (auto pnode : vertices()) {
            result.push_back(pnode->p);
        }
        return result;
    }

    pNode newVertex(const Point& point, bool source = false) {
        auto pnode = &_nodes.emplace_back(point);
        pnode->source = source;
        if (_root) {
            InsertVertex(pnode, _root->prev);
        } else {
            pnode->prev = pnode->next = pnode;
            _root = pnode;
        }
        return pnode;
    }

    /** @brief Inserts an owned node along an edge of this polygon. */
    pNode insertVertex(const Point& point, const Edge& edge, double alpha) {
        if (!edge.one || findVertex(edge.one) == _nodes.end()) {
            throw std::invalid_argument("Edge start must belong to this polygon");
        }
        auto successor = edge.one->next;
        if (alpha > -1.0) {
            while (successor != edge.one && !successor->source && successor->alpha < alpha) {
                successor = successor->next;
            }
        }
        auto pnode = &_nodes.emplace_back(point, alpha);
        InsertVertex(pnode, successor->prev);
        return pnode;
    }

    void removeVertex(pNode pnode) {
        auto owned = findVertex(pnode);
        if (owned == _nodes.end()) {
            return;
        }
        unlink(*owned);
        if (_root == pnode) {
            _root = pnode->next == pnode ? nullptr : pnode->next;
        }
        pnode->prev->next = pnode->next;
        pnode->next->prev = pnode->prev;
        _nodes.erase(owned);
    }

    void clear() {
        for (auto& node : _nodes) {
            unlink(node);
        }
        _nodes.clear();
        _root = nullptr;
    }
    
    bool closed() const {
        return true;
    }

    bool empty() const {
        return _nodes.empty();
    }

    unsigned int size() const {
        return static_cast<unsigned int>(_nodes.size());
    }

    NodeIterator vertices(IteratorType type = IteratorType::ALL, pNode first = nullptr) const {
        NodeIterator range;
        range.root = first ? first : _root;
        range.iterType = type;
        return range;
    }

    EdgeIterator edges(IteratorType type = IteratorType::ALL) const {
        EdgeIterator range;
        range.root = _root;
        range.iterType = type;
        return range;
    }

    /** @brief Tests containment using the clipping algorithm's odd-even rule. */
    bool pointInPoly(const Point& point) const {
        bool inside = false;
        for (auto edge : edges()) {
            const auto& one = edge.one->p;
            const auto& two = edge.two->p;
            if ((one.y() < point.y()) == (two.y() < point.y())) {
                continue;
            }
            if (two.x() > point.x() && one.x() >= point.x()) {
                inside = !inside;
            } else if ((two.x() > point.x() || one.x() >= point.x())
                       && ((OrientSimple2D(WidePoint(one), WidePoint(two), WidePoint(point)) > 0) == (two.y() > one.y()))) {
                inside = !inside;
            }
        }
        return inside;
    }

    bool allOnOn() const {
        for (auto pnode : vertices()) {
            if (pnode->label != IntersectionLabel::ON_ON) {
                return false;
            }
        }
        return true;
    }
    /**
     * @brief Checks whether the ring is free of crossings for the requested operation.
     *
     * Ordinary and delayed crossings make this check return false. For a union
     * (@p union_case is true), ordinary and delayed bounces also return false.
     */
    bool noCrossingVertex(bool union_case = false) const {
        for (auto pnode : vertices(IteratorType::INTERSECTION)) {
            const auto label = pnode->label;
            if (   label == IntersectionLabel::CROSSING 
                || label == IntersectionLabel::DELAYED_CROSSING
                || (union_case && 
                     (   label == IntersectionLabel::BOUNCING
                      || label == IntersectionLabel::DELAYED_BOUNCING))) {
                return false;
            }
        }
        return true;
    }

    /** @brief Finds a non-intersection point or a midpoint off the shared edges. */
    std::optional<Point> getNonIntersectionPoint() const {
        if (auto pnode = nonIntersectionVertex()) {
            return pnode->p;
        }
        if (auto pnode = midpointEdgeStart()) {
            return midpoint(pnode);
        }
        return std::nullopt;
    }

    /** @brief Finds a non-intersection node or inserts a temporary midpoint. */
    pNode getNonIntersectionVertex() {
        if (auto pnode = nonIntersectionVertex()) {
            return pnode;
        }
        if (auto pnode = midpointEdgeStart()) {
            return insertVertex(midpoint(pnode), Edge(pnode, pnode->next), -1.0);
        }
        return nullptr;
    }

private:
    using WidePoint = Point_<long double, 2>;

    std::list<Node> _nodes;
    pNode _root = nullptr;

    void swap(ClippingPolygon_& other) noexcept {
        _nodes.swap(other._nodes);
        std::swap(_root, other._root);
    }

    static void unlink(Node& node) {
        if (node.neighbour && node.neighbour->neighbour == &node) {
            node.neighbour->neighbour = nullptr;
        }
        node.neighbour = nullptr;
    }

    typename std::list<Node>::iterator findVertex(pNode target) {
        return std::find_if(_nodes.begin(), _nodes.end(),
                            [target](const Node& item) { return &item == target; });
    }

    pNode nonIntersectionVertex() const {
        for (auto pnode : vertices()) {
            if (!pnode->intersection) {
                return pnode;
            }
        }
        return nullptr;
    }

    pNode midpointEdgeStart() const {
        for (auto edge : edges()) {
            auto paired = edge.one->neighbour;
            auto nextPaired = edge.two->neighbour;
            if (paired && nextPaired && nextPaired != paired->prev && nextPaired != paired->next) {
                return edge.one;
            }
        }
        return nullptr;
    }

    static Point midpoint(pNode pnode) {
        const auto& one = pnode->p;
        const auto& two = pnode->next->p;
        return Point(static_cast<TYPE>((static_cast<long double>(one.x()) + two.x()) / 2),
                     static_cast<TYPE>((static_cast<long double>(one.y()) + two.y()) / 2));
    }
};

}

#endif

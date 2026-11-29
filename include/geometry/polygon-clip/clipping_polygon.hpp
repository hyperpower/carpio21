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
 * @brief Owns a circular polygon boundary and its clipping vertices.
 *
 * Use the polygon's editing methods to keep the boundary and its point chain
 * in sync. Vertex handles remain valid until their vertex is removed.
 */
template<class TYPE>
class ClippingPolygon_ : protected Polygon_<TYPE, 2> {
public:
    using Base = Polygon_<TYPE, 2>;
    using Point = typename Base::Point;
    using PointChain = typename Base::PointChain;
    using Vertex = ClippingVertex_<TYPE>;
    using pNode = typename Vertex::pNode;
    using Edge = ClippingEdge_<TYPE>;
    using VertexIterator = ClippingVertexIterator_<TYPE>;
    using EdgeIterator = ClippingEdgeIterator_<TYPE>;
    
    using Base::closed;
    using Base::empty;
    using Base::size;
    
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
        for (auto vertex : vertices()) {
            result.push_back(vertex->p);
        }
        return result;
    }

    pNode newVertex(const Point& point, bool source = false) {
        auto vertex = addVertex(point, -1.0, this->_lpoints.end());
        vertex->source = source;
        if (_root) {
            InsertVertex(vertex, _root->prev);
        } else {
            vertex->prev = vertex->next = vertex;
            _root = vertex;
        }
        return vertex;
    }

    /** @brief Inserts an owned vertex along an edge of this polygon. */
    pNode insertVertex(const Point& point, const Edge& edge, double alpha) {
        if (!edge.one || findPoint(edge.one) == this->_lpoints.end()) {
            throw std::invalid_argument("Edge start must belong to this polygon");
        }
        auto successor = edge.one->next;
        if (alpha > -1.0) {
            while (successor != edge.one && !successor->source && successor->alpha < alpha) {
                successor = successor->next;
            }
        }
        auto pointPosition = successor == _root ? this->_lpoints.end() : findPoint(successor);
        auto vertex = addVertex(point, alpha, pointPosition);
        InsertVertex(vertex, successor->prev);
        return vertex;
    }

    void removeVertex(pNode vertex) {
        auto owned = std::find_if(_vertices.begin(), _vertices.end(),
                                  [vertex](const Vertex& item) { return &item == vertex; });
        if (owned == _vertices.end()) {
            return;
        }
        auto position = findPoint(vertex);
        unlink(*owned);
        if (_root == vertex) {
            _root = vertex->next == vertex ? nullptr : vertex->next;
        }
        vertex->prev->next = vertex->next;
        vertex->next->prev = vertex->prev;
        this->_lpoints.erase(position);
        _vertices.erase(owned);
    }

    void clear() {
        for (auto& vertex : _vertices) {
            unlink(vertex);
        }
        _vertices.clear();
        this->_lpoints.clear();
        _root = nullptr;
    }

    VertexIterator vertices(IteratorType type = IteratorType::ALL, pNode first = nullptr) const {
        VertexIterator range;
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
        for (auto vertex : vertices()) {
            if (vertex->label != IntersectionLabel::ON_ON) {
                return false;
            }
        }
        return true;
    }

    bool noCrossingVertex(bool union_case = false) const {
        for (auto vertex : vertices(IteratorType::INTERSECTION)) {
            const auto label = vertex->label;
            if (label == IntersectionLabel::CROSSING || label == IntersectionLabel::DELAYED_CROSSING
                || (union_case && (label == IntersectionLabel::BOUNCING
                                   || label == IntersectionLabel::DELAYED_BOUNCING))) {
                return false;
            }
        }
        return true;
    }

    /** @brief Finds a non-intersection point or a midpoint off the shared edges. */
    std::optional<Point> getNonIntersectionPoint() const {
        if (auto vertex = nonIntersectionVertex()) {
            return vertex->p;
        }
        if (auto vertex = midpointEdgeStart()) {
            return midpoint(vertex);
        }
        return std::nullopt;
    }

    /** @brief Finds a non-intersection vertex or inserts a temporary midpoint. */
    pNode getNonIntersectionVertex() {
        if (auto vertex = nonIntersectionVertex()) {
            return vertex;
        }
        if (auto vertex = midpointEdgeStart()) {
            return insertVertex(midpoint(vertex), Edge(vertex, vertex->next), -1.0);
        }
        return nullptr;
    }

private:
    using PointIterator = typename PointChain::iterator;
    using WidePoint = Point_<long double, 2>;

    std::list<Vertex> _vertices;
    pNode _root = nullptr;

    void swap(ClippingPolygon_& other) noexcept {
        _vertices.swap(other._vertices);
        this->_lpoints.swap(other._lpoints);
        std::swap(_root, other._root);
    }

    static void unlink(Vertex& vertex) {
        if (vertex.neighbour && vertex.neighbour->neighbour == &vertex) {
            vertex.neighbour->neighbour = nullptr;
        }
        vertex.neighbour = nullptr;
    }

    PointIterator findPoint(pNode target) {
        auto position = this->_lpoints.begin();
        for (auto vertex : vertices()) {
            if (vertex == target) {
                return position;
            }
            ++position;
        }
        return this->_lpoints.end();
    }

    pNode addVertex(const Point& point, double alpha, PointIterator position) {
        _vertices.emplace_back(point, alpha);
        try {
            this->_lpoints.insert(position, point);
        } catch (...) {
            _vertices.pop_back();
            throw;
        }
        return &_vertices.back();
    }

    pNode nonIntersectionVertex() const {
        for (auto vertex : vertices()) {
            if (!vertex->intersection) {
                return vertex;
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

    static Point midpoint(pNode vertex) {
        const auto& one = vertex->p;
        const auto& two = vertex->next->p;
        return Point(static_cast<TYPE>((static_cast<long double>(one.x()) + two.x()) / 2),
                     static_cast<TYPE>((static_cast<long double>(one.y()) + two.y()) / 2));
    }
};

}

#endif

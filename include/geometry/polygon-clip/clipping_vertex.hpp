#ifndef _CLIPPING_VERTEX_HPP_
#define _CLIPPING_VERTEX_HPP_

#include "geometry/objects/basic/point.hpp"
#include "clipping_define.hpp"

namespace carpio {

template<class TYPE>
class ClippingVertex_ {
public:
    using Point = Point_<TYPE, 2>;
    using Self = ClippingVertex_<TYPE>;
    using pNode = Self*;

    Point p;                        ///< Vertex coordinates.
    pNode prev = nullptr;           ///< Previous vertex on the same boundary.
    pNode next = nullptr;           ///< Next vertex on the same boundary.
    pNode neighbour = nullptr;      ///< Paired vertex on the other boundary.
    bool source = false;            ///< Whether this is an original polygon vertex.
    bool intersection = false;      ///< Whether this vertex marks an intersection.
    double alpha = -1.0;            ///< Relative position on the original edge.
    IntersectionLabel label = IntersectionLabel::NONE;
    EntryExitLabel enex = EntryExitLabel::NEITHER;

    ClippingVertex_() = default;

    ClippingVertex_(const TYPE& x, const TYPE& y) : p(x, y) {
    }

    ClippingVertex_(const Point& point, double alpha = -1.0)
        : p(point), intersection(alpha > -1.0), alpha(alpha) {
    }
};

/**
 * @brief Traverses a circular boundary from a selected starting vertex.
 *
 * The range borrows the boundary nodes, which must remain linked during
 * traversal. A null root produces an empty range.
 */
template<class TYPE>
class ClippingVertexIterator_ {
public:
    using Vertex = ClippingVertex_<TYPE>;
    using pNode = typename Vertex::pNode;

    class iterator {
    public:
        iterator() = default;

        iterator(pNode root, IteratorType type)
            : _root(root), _current(root), _type(type) {
            while (_current && !_matches()) {
                _advance();
            }
        }

        pNode operator*() const {
            return _current;
        }

        iterator& operator++() {
            do {
                _advance();
            } while (_current && !_matches());
            return *this;
        }

        bool operator==(const iterator& other) const {
            return _current == other._current
                && (!_current || (_root == other._root && _type == other._type));
        }

        bool operator!=(const iterator& other) const {
            return !(*this == other);
        }

    private:
        pNode _root = nullptr;
        pNode _current = nullptr;
        IteratorType _type = IteratorType::ALL;

        void _advance() {
            _current = _current->next;
            if (_current == _root) {
                _current = nullptr;
            }
        }

        bool _matches() const {
            switch (_type) {
                case IteratorType::SOURCE:
                    return _current->source;
                case IteratorType::INTERSECTION:
                    return _current->intersection;
                case IteratorType::CROSSING_INTERSECTION:
                    return _current->intersection
                        && _current->label == IntersectionLabel::CROSSING;
                case IteratorType::ALL:
                    return true;
            }
            return false;
        }
    };

    pNode root = nullptr;                  ///< Starting vertex for the range.
    IteratorType iterType = IteratorType::ALL; ///< Vertex filter.

    iterator begin() const {
        return iterator(root, iterType);
    }

    iterator end() const {
        return iterator();
    }
};

}

#endif

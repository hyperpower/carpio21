#ifndef _CLIPPING_EDGE_HPP_
#define _CLIPPING_EDGE_HPP_

#include "clipping_vertex.hpp"

namespace carpio {

/**
 * @brief A directed edge between two clipping vertices.
 */
template<class TYPE>
class ClippingEdge_ {
public:
    using Vertex = ClippingVertex_<TYPE>;
    using pNode = typename Vertex::pNode;

    pNode one;  ///< Start vertex.
    pNode two;  ///< End vertex.

    ClippingEdge_(pNode one, pNode two) : one(one), two(two) {
    }
};

/**
 * @brief Inserts a vertex into a circular clipping boundary.
 *
 * With an edge position greater than -1, the search advances past vertices
 * with smaller positions and stops at the next source vertex at the latest.
 * Otherwise, insertion takes place immediately after the given vertex.
 *
 * @param vertex Detached vertex to insert.
 * @param current Vertex on the boundary from which to start the search.
 * @param alpha Relative position on the original edge, or -1 for immediate insertion.
 */
template<class TYPE>
void InsertVertex(ClippingVertex_<TYPE>* vertex,
                  ClippingVertex_<TYPE>* current,
                  double alpha = -1.0) {
    auto successor = current->next;
    if (alpha > -1.0) {
        while (!successor->source && successor->alpha < alpha) {
            successor = successor->next;
        }
    }

    vertex->prev = successor->prev;
    vertex->next = successor;
    successor->prev->next = vertex;
    successor->prev = vertex;
}

/**
 * @brief Inserts a vertex along an edge using the vertex's relative position.
 */
template<class TYPE>
void InsertVertex(ClippingVertex_<TYPE>* vertex, const ClippingEdge_<TYPE>& edge) {
    InsertVertex(vertex, edge.one, vertex->alpha);
}

/**
 * @brief Traverses all or only original edges of a circular boundary.
 *
 * SOURCE skips inserted vertices. Both modes include the closing edge when
 * at least two vertices match. The range borrows the boundary nodes.
 */
template<class TYPE>
class ClippingEdgeIterator_ {
public:
    using Edge = ClippingEdge_<TYPE>;
    using pNode = typename Edge::pNode;
    using VertexIterator = typename ClippingVertexIterator_<TYPE>::iterator;

    class iterator {
    public:
        iterator() = default;

        explicit iterator(VertexIterator first) : _current(first), _next(first) {
            if (first != VertexIterator()) {
                ++_next;
                if (_next != VertexIterator()) {
                    _first = *first;
                } else {
                    _current = VertexIterator();
                }
            }
        }

        Edge operator*() const {
            return Edge(*_current, _next == VertexIterator() ? _first : *_next);
        }

        iterator& operator++() {
            _current = _next;
            if (_next != VertexIterator()) {
                ++_next;
            }
            return *this;
        }

        bool operator==(const iterator& other) const {
            return _current == other._current;
        }

        bool operator!=(const iterator& other) const {
            return !(*this == other);
        }

    private:
        VertexIterator _current;
        VertexIterator _next;
        pNode _first = nullptr;
    };

    pNode root = nullptr;                  ///< Starting vertex for the range.
    IteratorType iterType = IteratorType::ALL; ///< Edge filter.

    iterator begin() const {
        if (iterType == IteratorType::ALL || iterType == IteratorType::SOURCE) {
            return iterator(VertexIterator(root, iterType));
        }
        return end();
    }

    iterator end() const {
        return iterator();
    }
};

}

#endif

#ifndef _POINTS_LINK_HPP_
#define _POINTS_LINK_HPP_

#include "geometry/objects/basic/point.hpp"
#include "geometry/objects/basic/point_chain.hpp"

#include <list>

namespace carpio {

struct ClipTag {};
struct ObjectTag {};

template<class TYPE>
struct PointsNode_ {
    typedef Point_<TYPE, 2> Point;
    typedef const Point* cpPoint;
    typedef PointsNode_<TYPE>* pNode;

    enum class Type : int {
        NewPoint        = 0,
        ClipPoint       = 1,
        ObjectPoint     = 2,
        ClipObjectPoint = 3,
    };

    int    type;
    cpPoint point;

    pNode prev;
    pNode next;
    pNode pair;

    PointsNode_(cpPoint p, int t) :
            type(t), point(p),
            prev(nullptr), next(nullptr), pair(nullptr) {
    }

    PointsNode_(cpPoint p, Type t) :
            PointsNode_(p, static_cast<int>(t)) {
    }
};

template<class TYPE, class ROLE>
struct PointsLinkRole_;

template<class TYPE>
struct PointsLinkRole_<TYPE, ClipTag> {
    typedef PointsNode_<TYPE> Node;

    static typename Node::Type node_type() {
        return Node::Type::ClipPoint;
    }
};

template<class TYPE>
struct PointsLinkRole_<TYPE, ObjectTag> {
    typedef PointsNode_<TYPE> Node;

    static typename Node::Type node_type() {
        return Node::Type::ObjectPoint;
    }
};

template<class TYPE, class ROLE>
class PointsLink_ {
public:
    typedef TYPE Vt;
    typedef Point_<TYPE, 2> Point;
    typedef PointChain_<TYPE, 2> PointChain;
    typedef PointsNode_<TYPE> Node;
    typedef Node* pNode;
    typedef const Point* cpPoint;

    PointsLink_() : _start(nullptr) {
    }

    explicit PointsLink_(const PointChain& points) :
            _start(nullptr) {
        build(points);
    }

    PointsLink_(const PointsLink_&) = delete;
    PointsLink_& operator=(const PointsLink_&) = delete;

    void build(const PointChain& points) {
        clear();
        for (auto& p : points) {
            append(&p);
        }
    }

    void clear() {
        _nodes.clear();
        _start = nullptr;
    }

    pNode append(cpPoint point) {
        return append(point, PointsLinkRole_<TYPE, ROLE>::node_type());
    }

    pNode append(cpPoint point, typename Node::Type type) {
        _nodes.emplace_back(point, type);
        pNode node = &(_nodes.back());
        pNode tail = last();
        if (_start == nullptr) {
            _start = node;
        } else {
            tail->next = node;
            node->prev = tail;
        }
        return node;
    }

    pNode start() const {
        return _start;
    }

    pNode last() const {
        pNode current = _start;
        if (current == nullptr) {
            return nullptr;
        }
        while (current->next != nullptr) {
            current = current->next;
        }
        return current;
    }

    pNode next_loop(pNode current) const {
        if (current == nullptr) {
            return nullptr;
        }
        return current->next == nullptr ? _start : current->next;
    }

    pNode prev_loop(pNode current) const {
        if (current == nullptr) {
            return nullptr;
        }
        return current->prev == nullptr ? last() : current->prev;
    }

    template<class FUN>
    void for_each_node(FUN fun) const {
        pNode current = _start;
        while (current != nullptr) {
            fun(current);
            current = current->next;
        }
    }

    template<class FUN>
    void for_each_edge(FUN fun) const {
        pNode first = _start;
        if (first == nullptr) {
            return;
        }
        while (first->next != nullptr) {
            pNode second = first->next;
            fun(first, second);
            first = second;
        }
        fun(first, _start);
    }

    unsigned int size() const {
        return static_cast<unsigned int>(_nodes.size());
    }

    bool empty() const {
        return _nodes.empty();
    }

protected:
    pNode _start;
    std::list<Node> _nodes; 
};

}

#endif

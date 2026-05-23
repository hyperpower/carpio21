#ifndef _VERTEX_NODE_HPP_
#define _VERTEX_NODE_HPP_

#include "geometry/objects/basic/point.hpp"

namespace carpio {

template<class TYPE>
struct VertexNode_ {
    typedef Point_<TYPE, 2> Point;
    typedef VertexNode_<TYPE>* pNode;

    enum class Type : int {
        NewPoint        = 0,
        ClipPoint       = 1,
        ObjectPoint     = 2,
        ClipObjectPoint = 3,
    };

    int   type;
    Point point;

    pNode prevc; // previous clip
    pNode nextc; // next clip
    pNode prevo; // previous object
    pNode nexto; // next object

    VertexNode_(const Point& p, int t) :
            type(t), point(p),
            prevc(nullptr), nextc(nullptr),
            prevo(nullptr), nexto(nullptr) {
    }

    VertexNode_(const Point& p, Type t) :
            VertexNode_(p, static_cast<int>(t)) {
    }
};

}

#endif

#ifndef _O_FACE_HPP_
#define _O_FACE_HPP_

#include "domain/octree/octree_define.hpp"

namespace carpio {

template<class GRID>
class OFace_ {
public:
    using Grid = GRID;
    using const_pNode = typename Grid::const_pNode;

    OFace_(const_pNode owner, const_pNode neighbor, Axes axis, Orientation ori)
        : _owner(owner), _neighbor(neighbor), _axis(axis), _orientation(ori) {}

    const_pNode owner() const { return _owner; }
    const_pNode neighbor() const { return _neighbor; }
    Axes axis() const { return _axis; }
    Orientation orientation() const { return _orientation; }

protected:
    const_pNode _owner;
    const_pNode _neighbor;
    Axes _axis;
    Orientation _orientation;
};

}

#endif

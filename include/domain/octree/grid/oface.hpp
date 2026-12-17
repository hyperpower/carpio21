#ifndef _O_FACE_HPP_
#define _O_FACE_HPP_

#include "domain/octree/octree_define.hpp"

#include <concepts>

namespace carpio {

template<class GRID>
class OFace_ {
public:
    using Grid = GRID;
    using const_pNode = typename Grid::const_pNode;
    using Point = typename Grid::Point;
    using vt = typename Grid::vt;

    OFace_(const_pNode owner, const_pNode neighbor, Axes axis, Orientation ori,
           bool boundary = false)
        : _owner(owner), _neighbor(neighbor), _axis(axis), _orientation(ori),
          _boundary(boundary || !neighbor) {}

    // Grid ranges are inherited from OGrid_ by both concrete grid types.
    template<class OtherGrid>
        requires std::same_as<const_pNode, typename OtherGrid::const_pNode>
    OFace_(const OFace_<OtherGrid>& other)
        : OFace_(other.owner(), other.neighbor(), other.axis(), other.orientation(),
                 other.is_boundary()) {}

    const_pNode owner()    const { return _owner; }
    const_pNode neighbor() const { return _neighbor; }
    Axes        axis()     const { return _axis; }
    Orientation orientation() const { return _orientation; }
    DirectionCode direction() const { return ToFaceDirection(_orientation, _axis); }

    bool is_boundary() const { return _boundary; }
    // The finer leaf owns an interior patch. Equal levels use the negative side.
    bool is_canonical() const {
        return is_boundary() || is_fine_to_coarse()
            || (is_same_level() && _orientation == _M_);
    }
    bool is_same_level() const {
        return !_boundary && _owner->level() == _neighbor->level();
    }
    bool is_coarse_to_fine() const {
        return !_boundary && _owner->level() < _neighbor->level();
    }
    bool is_fine_to_coarse() const {
        return !_boundary && _owner->level() > _neighbor->level();
    }

    Point center() const {
        auto point = _patch_node()->cell.center();
        point(_axis) = _owner->cell.get(_orientation, _axis);
        return point;
    }

    vt area() const {
        const auto& cell = _patch_node()->cell;
        vt result = 1;
        for (auto axis : ArrAxes<Grid::Dim>()) {
            if (axis != _axis) result *= cell.get_d(axis);
        }
        return result;
    }

protected:
    const_pNode _owner;
    const_pNode _neighbor;
    Axes _axis;
    Orientation _orientation;
    bool _boundary;

    // The finer cell determines the tangential extent of a subface.
    const_pNode _patch_node() const {
        return _neighbor && _neighbor->level() > _owner->level() ? _neighbor : _owner;
    }
};

}

#endif

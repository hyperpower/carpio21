#ifndef _POLYGON_CLIP_HPP_
#define _POLYGON_CLIP_HPP_

#include "geometry/boolean/boolean_base.hpp"
#include "geometry/objects/basic/point_chain.hpp"
#include "geometry/polygon-clip/points_link.hpp"

#include <vector>

namespace carpio {

template<class TYPE>
class PolygonClip_ {
public:
    typedef TYPE Vt;
    typedef PointChain_<TYPE, 2> PointChain;
    typedef PointsLink_<TYPE, ClipTag> ClipLink;
    typedef PointsLink_<TYPE, ObjectTag> ObjectLink;

    PolygonClip_() = default;

    PolygonClip_(const PointChain& clip, const PointChain& object) :
            _clip(clip), _object(object) {
    }

    const ClipLink& clip() const {
        return _clip;
    }

    const ObjectLink& object() const {
        return _object;
    }

    std::vector<PointChain> output(BoolOp op = BoolOp::Intersection) const {
        (void)op;
        return std::vector<PointChain>();
    }

protected:
    ClipLink _clip;
    ObjectLink _object;
};

}

#endif

#ifndef _O_INTERPOLATE_HPP_
#define _O_INTERPOLATE_HPP_

#include "ocommon.hpp"
#include "domain/octree/grid/oface.hpp"

namespace carpio {

template<class FIELD>
typename FIELD::ValueType GradientNormal(
        const FIELD&, const OFace_<typename FIELD::Grid>&) {
    throw std::logic_error("Octree face normal gradients are not implemented");
}

}

#endif

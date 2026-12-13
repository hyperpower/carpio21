#ifndef _O_COMMON_HPP_
#define _O_COMMON_HPP_

#include "domain/base/base_operator.hpp"
#include "domain/octree/field/ofield_center.hpp"

#include <stdexcept>

namespace carpio {

template<class FIELD>
FIELD IntVolume(const FIELD&, OFieldCenterTag) {
    throw std::logic_error("Octree volume integration is not implemented");
}

}

#endif

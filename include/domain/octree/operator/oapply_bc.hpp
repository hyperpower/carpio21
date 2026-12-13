#ifndef _O_APPLY_BC_HPP_
#define _O_APPLY_BC_HPP_

#include "ocommon.hpp"

namespace carpio {

template<class FIELD, class VALUE_TAG>
void ApplyBoundaryValue(FIELD&, const BoundaryIndex&, const Vt&,
                        OFieldCenterTag, VALUE_TAG) {
    throw std::logic_error("Octree boundary conditions are not implemented");
}

}

#endif

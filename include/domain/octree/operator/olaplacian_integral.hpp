#ifndef _O_LAPLACIAN_INTEGRAL_HPP_
#define _O_LAPLACIAN_INTEGRAL_HPP_

#include "ocommon.hpp"

namespace carpio {

template<class FIELD, class BI>
FIELD IntegralLaplacian(const FIELD&, const BI&, double, OFieldCenterTag) {
    throw std::logic_error("Octree integral Laplacian is not implemented");
}

}

#endif

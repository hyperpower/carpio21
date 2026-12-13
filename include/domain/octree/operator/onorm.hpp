#ifndef _O_NORM_HPP_
#define _O_NORM_HPP_

#include "ocommon.hpp"

namespace carpio {

template<class FIELD>
typename FIELD::ValueType _Norm1(const FIELD&, OFieldCenterTag) {
    throw std::logic_error("Octree L1 norm is not implemented");
}

template<class FIELD>
typename FIELD::ValueType _Norm2(const FIELD&, OFieldCenterTag) {
    throw std::logic_error("Octree L2 norm is not implemented");
}

template<class FIELD>
typename FIELD::ValueType _NormInf(const FIELD&, OFieldCenterTag) {
    throw std::logic_error("Octree infinity norm is not implemented");
}

}

#endif

#ifndef _O_FIELD_CENTER_HPP_
#define _O_FIELD_CENTER_HPP_

#include "ofield.hpp"

#include <stdexcept>

namespace carpio {

struct OFieldCenterTag : public OFieldTag {};

template<St DIM, class VT, class GRID, class GHOST, class ORDER>
class OFieldCenter_ : public OField_<DIM, VT, GRID, GHOST, ORDER> {
public:
    using Base = OField_<DIM, VT, GRID, GHOST, ORDER>;
    using Tag = OFieldCenterTag;
    using LocationTag = CenterTag;
    using Index = typename Base::Index;
    using ValueType = typename Base::ValueType;
    using Base::Base;

    ValueType& operator()(Index) {
        throw std::logic_error("Octree center field storage is not implemented");
    }

    const ValueType& operator()(Index) const {
        throw std::logic_error("Octree center field storage is not implemented");
    }
};

}

#endif

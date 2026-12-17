#ifndef _O_ORDER_VECTOR_HPP_
#define _O_ORDER_VECTOR_HPP_

#include "oorder.hpp"

#include <type_traits>
#include <vector>

namespace carpio {

template<class GRID, class GHOST, class LOCTAG, class ENTITY>
class OOrderVector_ : public OOrder_<GRID, GHOST, LOCTAG> {
public:
    using Base = OOrder_<GRID, GHOST, LOCTAG>;
    using Base::Base;
    using Entity = ENTITY;
    using OrderVector = std::vector<Entity>;
    using const_iterator = typename OrderVector::const_iterator;
    using iterator = const_iterator;
    using const_reference = std::conditional_t<std::is_pointer_v<Entity>, Entity, const Entity&>;

    St size() const override {
        _check_valid();
        return _ov.size();
    }

    const_reference operator[](St idx) const {
        _check_valid();
        return _ov.at(idx);
    }

    const_iterator begin() const {
        _check_valid();
        return _ov.begin();
    }

    const_iterator end() const {
        _check_valid();
        return _ov.end();
    }

protected:
    OrderVector _ov;

    virtual void _check_valid() const {}
};

}

#endif

#ifndef _O_FACE_ITERATOR_HPP_
#define _O_FACE_ITERATOR_HPP_

#include "oface.hpp"

#include <iterator>
#include <stdexcept>

namespace carpio {

template<class GRID>
class OFaceIterator_ {
public:
    using value_type = OFace_<GRID>;
    using difference_type = std::ptrdiff_t;
    using pointer = const value_type*;
    using reference = const value_type&;

    OFaceIterator_() = default;

    reference operator*() const {
        throw std::logic_error("Octree face traversal is not implemented");
    }

    OFaceIterator_& operator++() {
        throw std::logic_error("Octree face traversal is not implemented");
    }
};

}

#endif

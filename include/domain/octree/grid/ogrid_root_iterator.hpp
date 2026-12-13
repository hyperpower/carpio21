#ifndef _OGRID_ROOT_ITERATOR_H_
#define _OGRID_ROOT_ITERATOR_H_

#include "domain/octree/octree_define.hpp"

#include <cstddef>
#include <iterator>
#include <type_traits>

namespace carpio {

template<class GRID, class NODE, class POINTER, class REFERENCE>
class OGridRootIterator_ {
    template<class, class, class, class>
    friend class OGridRootIterator_;

public:
    typedef std::bidirectional_iterator_tag iterator_category;
    typedef NODE value_type;
    typedef std::ptrdiff_t difference_type;
    typedef POINTER pointer;
    typedef REFERENCE reference;
    typedef typename GRID::Indices Indices;

protected:
    GRID* _grid;
    St _idx;
    OGridRootIteratorType _type = OGridRootIteratorType::INTERIOR;

public:
    OGridRootIterator_() :
        _grid(nullptr),
        _idx(0) {
    }

    OGridRootIterator_(GRID* grid, St idx,
                       OGridRootIteratorType type = OGridRootIteratorType::INTERIOR) :
        _grid(grid), _idx(idx), _type(type) {
        if (_grid && _type == OGridRootIteratorType::GHOST) {
            while (!at_end() && !_is_ghost()) ++_idx;
        }
    }

    template<
        class OG, class ON, class OP, class OR,
        std::enable_if_t<
            std::is_convertible<OG*, GRID*>::value
            && std::is_convertible<OP, POINTER>::value,
            int> = 0>
    OGridRootIterator_(const OGridRootIterator_<OG, ON, OP, OR>& other) :
        _grid(other._grid),
        _idx(other._idx),
        _type(other._type) {
    }

    reference operator*() const {
        ASSERT(_grid != nullptr);
        ASSERT(!at_end());
        return _type == OGridRootIteratorType::INTERIOR
            ? *_grid->root_node_1d_index(_idx)
            : *_grid->root_node_1d_storage_index(_idx);
    }

    pointer operator->() const {
        return &(operator*());
    }

    OGridRootIterator_& operator++() {
        ASSERT(_grid != nullptr);
        ASSERT(!at_end());
        do {
            ++_idx;
        } while (_type == OGridRootIteratorType::GHOST && !at_end() && !_is_ghost());
        return *this;
    }

    OGridRootIterator_ operator++(int) {
        OGridRootIterator_ old(*this);
        ++(*this);
        return old;
    }

    OGridRootIterator_& operator--() {
        ASSERT(_grid != nullptr);
        ASSERT(_idx > 0);
        do {
            --_idx;
        } while (_type == OGridRootIteratorType::GHOST && !_is_ghost());
        return *this;
    }

    OGridRootIterator_ operator--(int) {
        OGridRootIterator_ old(*this);
        --(*this);
        return old;
    }

    bool operator==(const OGridRootIterator_& other) const {
        return _grid == other._grid && _idx == other._idx && _type == other._type;
    }

    bool operator!=(const OGridRootIterator_& other) const {
        return !(*this == other);
    }

    bool at_end() const {
        return !_grid || _idx >= (_type == OGridRootIteratorType::INTERIOR
            ? _grid->size() : _grid->storage_size());
    }

    Indices indices() const {
        ASSERT(!at_end());
        return _type == OGridRootIteratorType::INTERIOR
            ? _grid->to_indices(_idx) : _grid->storage_1d_idx_to_indices(_idx);
    }

protected:
    bool _is_ghost() const {
        const auto index = indices();
        for (St d = 0; d < GRID::Dim; ++d) {
            if (index[d] < 0 || index[d] >= Int(_grid->size(d))) return true;
        }
        return false;
    }
};

}// namespace carpio

#endif

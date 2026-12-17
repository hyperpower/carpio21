#ifndef _O_ORDER_MORTON_CENTER_HPP_
#define _O_ORDER_MORTON_CENTER_HPP_

#include "morton_code.hpp"
#include "oorder_vector.hpp"

#include <algorithm>
#include <functional>
#include <vector>

namespace carpio {

template<class GRID, class GHOST>
class OOrderMorton_<GRID, GHOST, CenterTag>
    : public OOrderVector_<GRID, GHOST, CenterTag, typename GRID::const_pNode> {
public:
    using Base = OOrderVector_<GRID, GHOST, CenterTag, typename GRID::const_pNode>;
    typedef typename Base::Grid Grid;
    typedef typename Grid::Data Data;
    typedef typename Base::spGrid spGrid;
    typedef typename Base::spGhost spGhost;
    typedef typename Base::pNode pNode;
    typedef typename Base::const_pNode const_pNode;

    using iterator = typename Base::OrderVector::iterator;
    using Base::begin;
    using Base::end;

protected:
    std::vector<pNode> _roots_sorted;
    using Base::_ov;

public:
    OOrderMorton_() {
    }

    OOrderMorton_(spGrid spgrid, spGhost spghost) :
        Base(spgrid, spghost) {
        rebuild();
    }

    // Rebuild after refinement or coarsening, before using the order again.
    void rebuild() override {
        if (!this->_grid || !this->_ghost || !this->ghost().has_grid()
            || &this->ghost().grid() != this->_grid.get()) {
            throw std::invalid_argument("Morton order requires a matching grid and ghost");
        }
        ++this->_revision;
        _build_order_vector();
    }

    St get_order(const_pNode node) const {
        if (!node || !node->has_order_idx()) {
            throw std::invalid_argument("Node has no order index");
        }
        const St idx = node->order_idx();
        if (idx >= this->size() || _ov[idx] != node) {
            throw std::out_of_range("Node does not belong to this Morton order");
        }
        return idx;
    }

    iterator begin() {
        return _ov.begin();
    }

    iterator end() {
        return _ov.end();
    }

protected:
    auto _root_morton_code(const_pNode root) const {
        const auto indices = this->grid().storage_1d_idx_to_indices(root->root_xyz_idx());
        return EncodeGridMortonCode<Grid::Dim>(
            St(indices.i()),
            Grid::Dim >= 2 ? St(indices.j()) : 0,
            Grid::Dim >= 3 ? St(indices.k()) : 0);
    }

    bool _root_morton_less(const_pNode lhs, const_pNode rhs) const {
        const auto lhs_code = _root_morton_code(lhs);
        const auto rhs_code = _root_morton_code(rhs);
        if (lhs_code != rhs_code) {
            return lhs_code < rhs_code;
        }
        return lhs->root_xyz_idx() < rhs->root_xyz_idx();
    }

    void _build_roots_sorted() {
        _roots_sorted.clear();
        _roots_sorted.reserve(this->grid().size());

        for (auto& root : *this->_grid) {
            _roots_sorted.push_back(&root);
        }

        std::sort(_roots_sorted.begin(), _roots_sorted.end(),
                  std::bind_front(&OOrderMorton_::_root_morton_less, this));
    }

    void _build_order_vector() {
        // Old entries may point to deleted children. Only visit the live trees.
        _ov.clear();
        _build_roots_sorted();
        for (auto& root : this->_grid->roots(OGridRootIteratorType::GHOST)) {
            for (auto& node : root) {
                node.reset_order_idx();
            }
        }
        for (auto root : _roots_sorted) {
            for (auto& node : *root) {
                node.reset_order_idx();
                if (node.is_leaf() && !this->ghost().is_ghost(&node)) {
                    _ov.push_back(&node);
                    node.set_order_idx(_ov.size() - 1);
                }
            }
        }
    }
};

}

#endif

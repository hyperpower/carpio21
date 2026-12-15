#ifndef _O_ORDER_MORTON_HPP_
#define _O_ORDER_MORTON_HPP_

#include "morton.hpp"
#include "oorder.hpp"

#include <algorithm>
#include <type_traits>
#include <vector>

namespace carpio {

template<class GRID, class GHOST, class LOCTAG>
class OOrderMorton_ : public OOrder_<GRID, GHOST, LOCTAG> {
public:
    typedef OOrder_<GRID, GHOST, LOCTAG> Base;
    typedef typename Base::Grid Grid;
    typedef typename Grid::Data Data;
    typedef typename Base::spGrid spGrid;
    typedef typename Base::spGhost spGhost;
    typedef typename Base::pNode pNode;
    typedef typename Base::const_pNode const_pNode;

    typedef std::vector<const_pNode> OrderVector;
    typedef typename OrderVector::iterator iterator;
    typedef typename OrderVector::const_iterator const_iterator;

protected:
    std::vector<pNode> _roots_sorted;
    OrderVector _ov;

public:
    OOrderMorton_() {
    }

    OOrderMorton_(spGrid spgrid, spGhost spghost) :
        Base(spgrid, spghost) {
        rebuild();
    }

    // Rebuild after refinement or coarsening, before using the order again.
    void rebuild() {
        if (!this->_grid || !this->_ghost || !this->ghost().has_grid()
            || &this->ghost().grid() != this->_grid.get()) {
            throw std::invalid_argument("Morton order requires a matching grid and ghost");
        }
        if constexpr (std::is_same_v<LOCTAG, CenterTag>) {
            this->grid().check_center_order(this);
        }
        ++this->_revision;
        _build_order_vector();
    }

    const_pNode operator[](St idx) const {
        return _ov.at(idx);
    }

    St get_order(const_pNode node) const override {
        if (!node || !node->has_order_idx()) {
            throw std::invalid_argument("Node has no order index");
        }
        const St idx = node->order_idx();
        if (idx >= size() || _ov[idx] != node) {
            throw std::out_of_range("Node does not belong to this Morton order");
        }
        return idx;
    }

    St size() const override {
        return _ov.size();
    }

    iterator begin() override {
        return _ov.begin();
    }

    iterator end() override {
        return _ov.end();
    }

    const_iterator begin() const override {
        return _ov.begin();
    }

    const_iterator end() const override {
        return _ov.end();
    }

protected:
    void _build_roots_sorted() {
        _roots_sorted.clear();
        _roots_sorted.reserve(this->grid().size());

        for (auto& root : *this->_grid) {
            _roots_sorted.push_back(&root);
        }

        std::sort(_roots_sorted.begin(), _roots_sorted.end(), [this](const_pNode lhs, const_pNode rhs) {
            const auto lhs_indices = this->grid().storage_1d_idx_to_indices(lhs->root_xyz_idx());
            const auto rhs_indices = this->grid().storage_1d_idx_to_indices(rhs->root_xyz_idx());
            const auto lhs_code = EncodeGridMortonCode<Grid::Dim>(
                St(lhs_indices.i()),
                Grid::Dim >= 2 ? St(lhs_indices.j()) : 0,
                Grid::Dim >= 3 ? St(lhs_indices.k()) : 0);
            const auto rhs_code = EncodeGridMortonCode<Grid::Dim>(
                St(rhs_indices.i()),
                Grid::Dim >= 2 ? St(rhs_indices.j()) : 0,
                Grid::Dim >= 3 ? St(rhs_indices.k()) : 0);

            if (lhs_code != rhs_code) {
                return lhs_code < rhs_code;
            }
            return lhs->root_xyz_idx() < rhs->root_xyz_idx();
        });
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

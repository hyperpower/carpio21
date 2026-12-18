#ifndef CARPIO_SBC_GHOST_CENTER_HPP
#define CARPIO_SBC_GHOST_CENTER_HPP

#include "domain/base/indices.hpp"
#include "domain/boundary/boundary_condition.hpp"
#include "domain/structure/ghost/regular.hpp"

#include <array>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace carpio {

// Prescribed ghost cell values. The regular storage layout assumes that all
// ghost cells lie outside a rectangular domain and that every side has the
// same number of ghost layers. Boundary subdivisions change only the boundary
// IDs, so SGhostSubdivisionTag inherits the SGhostRegularTag layout.
template<St DIM, class GHOST>
class SBoundaryConditionGhostCenter_ : public BoundaryCondition {
public:
    static constexpr St Dim = DIM;
    using Ghost = GHOST;
    using GhostTag = typename Ghost::Tag;
    using Grid = typename Ghost::Grid;
    using Index = typename Ghost::Index;
    using spGhost = std::shared_ptr<Ghost>;
    static_assert(Dim == Ghost::Dim);

    explicit SBoundaryConditionGhostCenter_(spGhost ghost)
        : _spghost(std::move(ghost)) {
        if (!_spghost) {
            throw std::invalid_argument("A ghost boundary requires a ghost object.");
        }
        _initial_arr(GhostTag{});
    }

    int type() const override { return _GHOST_VALUE_; }

    const Ghost& ghost() const { return *_spghost; }
    
    const Grid& grid() const { return ghost().grid(); }
    
    St size() const { return _arr.size(); }

    Vt& operator()(const Index& idx) { return _arr[_get_order(idx, GhostTag{})]; }

    const Vt& operator()(const Index& idx) const { return _arr[_get_order(idx, GhostTag{})]; }

    // Evaluate the initializer once per ghost cell, including all corners.
    template<class FUN>
    void assign(FUN&& fun) {
        _assign(fun, GhostTag{});
    }

private:
    struct Block {
        Index index_begin, index_size;
        St arr_offset, arr_end;
    };
    spGhost _spghost;
    std::array<Block, 2 * Dim> _blocks;
    std::vector<Vt> _arr;

    void _initial_arr(SGhostRegularTag) {
        const Idx g = grid().ghost_layer();
        Index lower;
        Index upper = grid().n();
        St count = 0;
        // Extend one axis at a time. Later blocks include the edges and
        // corners of earlier axes, so each ghost cell belongs to one block.
        for (St d = 0; d < Dim; ++d) {
            for (St side = 0; side < 2; ++side) {
                auto& block = _blocks[2 * d + side];
                block.index_begin = lower;
                block.index_begin[d] = side == 0 ? -g : upper[d];
                block.arr_offset = count;
                St size = 1;
                for (St a = 0; a < Dim; ++a) {
                    block.index_size[a] = a == d ? g : upper[a] - lower[a];
                    size *= block.index_size[a];
                }
                count += size;
                block.arr_end = count;
            }
            lower[d] -= g;
            upper[d] += g;
        }
        _arr.resize(count);
    }

    template<class FUN>
    void _assign(FUN& fun, SGhostRegularTag) {
        for (const auto& block : _blocks) {
            for (St i = block.arr_offset; i < block.arr_end; ++i) {
                Index idx = block.index_begin;
                St local = i - block.arr_offset;
                for (St d = 0; d < Dim; ++d) {
                    idx[d] += static_cast<Idx>(local % block.index_size[d]);
                    local /= block.index_size[d];
                }
                _arr[i] = fun(grid(), idx);
            }
        }
    }

    St _get_order(const Index& idx, SGhostRegularTag) const {
        const Idx g = grid().ghost_layer();
        const Block* block = nullptr;
        for (St d = 0; d < Dim; ++d) {
            const Idx n = grid().n(d);
            if (idx[d] < -g || idx[d] >= n + g) {
                throw std::out_of_range("Index exceeds the allocated ghost layers.");
            }
            if (idx[d] < 0 || idx[d] >= n) {
                block = &_blocks[2 * d + (idx[d] >= n)];
            }
        }
        if (!block) {
            throw std::out_of_range("Expected a ghost cell index.");
        }
        St local = 0;
        for (St d = Dim; d-- > 0;) {
            local = local * block->index_size[d] + (idx[d] - block->index_begin[d]);
        }
        return block->arr_offset + local;
    }
};

} // namespace carpio

#endif

#ifndef _O_FACE_ITERATOR_HPP_
#define _O_FACE_ITERATOR_HPP_

#include "oface.hpp"
#include "onode.hpp"

#include <iterator>
#include <optional>
#include <stdexcept>
#include <vector>

namespace carpio {

template<class GRID>
class OFaceIterator_ {
public:
    using iterator_category = std::input_iterator_tag;
    using value_type = OFace_<GRID>;
    using difference_type = std::ptrdiff_t;
    using pointer = const value_type*;
    using reference = const value_type&;
    using const_pNode = typename GRID::const_pNode;
    using LeafIterator = typename GRID::const_node_iterator;

    OFaceIterator_() = default;

    // Each interior face is visited once, with its normal along the negative axis.
    explicit OFaceIterator_(const GRID& grid) : _grid(&grid) {
        auto leaves = grid.nodes(ONodeIteratorType::LEAF);
        _leaf = leaves.begin();
        _end = leaves.end();
        if (_leaf != _end) _owner = &*_leaf;
        _seek();
    }

    // In local traversal all normals point out of the selected leaf.
    OFaceIterator_(const GRID& grid, const_pNode owner)
        : _grid(&grid), _owner(owner), _local(true) {
        if (!owner || !owner->is_leaf() || !IsNodeInGrid<GRID>(*owner, grid)
            || _is_ghost(owner)) {
            throw std::invalid_argument("Face traversal requires an interior leaf of this grid");
        }
        _seek();
    }

    bool at_end() const { return !_face; }

    reference operator*() const {
        return _face.value();
    }

    pointer operator->() const { return &**this; }

    OFaceIterator_& operator++() {
        ASSERT(!at_end());
        if (++_patch == _neighbors.size()) {
            ++_side;
            _seek();
        } else {
            _set_face();
        }
        return *this;
    }

    OFaceIterator_ operator++(int) {
        auto old = *this;
        ++*this;
        return old;
    }

    bool operator==(const OFaceIterator_& other) const {
        if (at_end() || other.at_end()) return at_end() == other.at_end();
        return _grid == other._grid && _local == other._local && _owner == other._owner
            && _side == other._side && _patch == other._patch;
    }

private:
    const GRID* _grid = nullptr;
    LeafIterator _leaf;
    LeafIterator _end;
    const_pNode _owner = nullptr;
    bool _local = false;
    St _side = 0;
    St _patch = 0;
    std::vector<const_pNode> _neighbors;
    std::optional<value_type> _face;

    bool _is_ghost(const_pNode node) const {
        const auto idx = _grid->storage_1d_idx_to_indices(node->root_xyz_idx());
        for (St d = 0; d < GRID::Dim; ++d) {
            if (idx[d] < 0 || idx[d] >= Int(_grid->size(d))) return true;
        }
        return false;
    }

    // Only descendants touching the shared plane contribute a subface.
    void _collect(const_pNode node, DirectionCode touching) {
        if (!node) return;
        if (node->is_leaf()) {
            _neighbors.push_back(node);
            return;
        }
        for (St i = 0; i < node->NumChildren; ++i) {
            if (IsOnDirection(i, touching)) _collect(node->child[i], touching);
        }
    }

    void _set_face() {
        const FaceDirection dir(FaceDirectionInOrder(_side));
        auto neighbor = _neighbors[_patch];
        _face.emplace(_owner, neighbor, dir.axes, dir.orientation, _is_ghost(neighbor));
    }

    void _seek() {
        _face.reset();
        _neighbors.clear();
        _patch = 0;
        while (_owner) {
            for (; _side < GRID::NumFaces; ++_side) {
                const auto dir = FaceDirectionInOrder(_side);
                // Reconnect after topology changes before reusing cached links.
                auto neighbor = _owner->get_neighbor(dir);
                if (!neighbor) neighbor = _grid->find_neighbor(_owner, dir);
                if (!neighbor) continue;
                // A missing child in a partial tree can yield its internal parent.
                if (neighbor->level() < _owner->level() && !neighbor->is_leaf()) continue;
                if (!_local && FaceDirection(dir).orientation == _P_ && !_is_ghost(neighbor)) {
                    continue;
                }
                _collect(neighbor, Opposite(dir));
                if (!_neighbors.empty()) {
                    _set_face();
                    return;
                }
            }
            if (_local || ++_leaf == _end) return;
            _owner = &*_leaf;
            _side = 0;
        }
    }
};

}

#endif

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

    // Visit each interior patch once, from its canonical owner.
    explicit OFaceIterator_(const GRID& grid, std::optional<Axes> axis = std::nullopt)
        : _grid(&grid) {
        _select_sides(axis);
        auto leaves = grid.nodes(ONodeIteratorType::LEAF);
        _leaf = leaves.begin();
        _end = leaves.end();
        if (_leaf != _end) _owner = &*_leaf;
        _seek();
    }

    // In local traversal all normals point out of the selected leaf.
    OFaceIterator_(const GRID& grid, const_pNode owner,
                   std::optional<Axes> axis = std::nullopt,
                   std::optional<Orientation> side = std::nullopt)
        : _grid(&grid), _owner(owner), _local(true) {
        _select_sides(axis, side);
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
        if (at_end() || other.at_end()) {
            return at_end() == other.at_end();
        }
        if (_grid != other._grid || _local != other._local) {
            return false;
        }
        if (_owner != other._owner) {
            return false;
        }
        if (_side_begin != other._side_begin || _side_end != other._side_end) {
            return false;
        }
        return _side == other._side && _patch == other._patch;
    }

private:
    const GRID* _grid = nullptr;
    LeafIterator _leaf;
    LeafIterator _end;
    const_pNode _owner = nullptr;
    bool _local = false;
    St _side_begin = 0;
    St _side_end = GRID::NumFaces;
    St _side = 0;
    St _patch = 0;
    std::vector<const_pNode> _neighbors;
    std::optional<value_type> _face;

    void _select_sides(std::optional<Axes> axis, std::optional<Orientation> side = std::nullopt) {
        if (side && (!axis || (*side != _M_ && *side != _P_))) {
            throw std::invalid_argument("Face traversal requires an axis and a positive or negative side");
        }
        if (!axis) return;
        if (static_cast<St>(*axis) >= GRID::Dim) {
            throw std::invalid_argument("Face axis exceeds grid dimension");
        }
        // FaceDirectionInOrder pairs the negative and positive sides of each axis.
        _side_begin = 2 * static_cast<St>(*axis) + (side == _P_ ? 1 : 0);
        _side_end = _side_begin + (side ? 1 : 2);
        _side = _side_begin;
    }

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
            for (; _side < _side_end; ++_side) {
                const auto dir = FaceDirectionInOrder(_side);
                // Reconnect after topology changes before reusing cached links.
                auto neighbor = _owner->get_neighbor(dir);
                if (!neighbor) neighbor = _grid->find_neighbor(_owner, dir);
                if (!neighbor) continue;
                // A missing child in a partial tree can yield its internal parent.
                if (neighbor->level() < _owner->level() && !neighbor->is_leaf()) continue;
                if (!_local && !_is_ghost(neighbor)) {
                    if (!neighbor->is_leaf()) continue;
                    const FaceDirection side(dir);
                    if (!value_type(_owner, neighbor, side.axes, side.orientation).is_canonical()) {
                        continue;
                    }
                }
                _collect(neighbor, Opposite(dir));
                if (!_neighbors.empty()) {
                    _set_face();
                    return;
                }
            }
            if (_local || ++_leaf == _end) return;
            _owner = &*_leaf;
            _side = _side_begin;
        }
    }
};

}

#endif

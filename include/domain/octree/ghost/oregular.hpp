#ifndef _O_GHOST_REGULAR_HPP_
#define _O_GHOST_REGULAR_HPP_

#include "domain/octree/ghost/oghost.hpp"

#include <stdexcept>

namespace carpio {

struct OGhostRegularTag : public OGhostTag {};

template<class GRID>
class OGhostRegular_ : public OGhost_<GRID> {
public:
    typedef OGhost_<GRID> Base;
    typedef GRID Grid;
    static const St Dim = Grid::Dim;

    typedef OGhostRegular_<Grid> Self;
    typedef typename Base::spGrid spGrid;
    typedef OGhostRegularTag Tag;

    typedef typename Base::DimTag DimTag;
    typedef typename Base::Indices Indices;
    typedef typename Base::Cell Cell;
    typedef typename Base::Node Node;
    typedef typename Base::pNode pNode;
    typedef typename Base::const_pNode const_pNode;
    typedef typename Grid::ref_Node ref_Node;
    typedef typename Grid::const_ref_Node const_ref_Node;
    typedef std::function<void(ref_Node)> FunNode;
    typedef std::function<void(const_ref_Node)> FunConstNode;

public:
    OGhostRegular_() :
        Base() {
    }

    explicit OGhostRegular_(spGrid spg) :
        Base(spg) {
    }

    virtual ~OGhostRegular_() = default;

    virtual std::string type() const {
        return "OGhostRegular";
    } 

    // Call after adapting the grid and before building orders and fields.
    // Coarsening can invalidate pointers into face and corner ghost subtrees.
    void sync_boundary() {
        if (!this->has_grid()) {
            throw std::logic_error("Boundary synchronization requires a grid");
        }
        auto& grid = this->grid();
        for (auto& ghost : grid.roots(OGridRootIteratorType::GHOST)) {
            // Each out-of-domain axis contributes one reflection at the boundary.
            const auto idx = grid.storage_1d_idx_to_indices(ghost.root_xyz_idx());
            DirectionCode dir = 0;
            for (St d = 0; d < Dim; ++d) {
                if (idx[d] < 0) {
                    dir |= ToFaceDirection(_M_, ToAxes(d));
                } else if (idx[d] >= Int(grid.size(d))) {
                    dir |= ToFaceDirection(_P_, ToAxes(d));
                }
            }
            if constexpr (Dim == 3) {
                // A two-axis offset denotes a 3D edge.
                if (IsCornerDirection(dir)) continue;
            }
            const auto* interior = grid.find_neighbor(&ghost, Opposite(dir));
            ASSERT(interior && !is_ghost(interior));
            _sync_boundary_node(*interior, ghost, dir);
        }
        grid.connect_neighbors();
    }

    void for_each_root(FunNode fun) {
        ASSERT(this->has_grid());
        if (!this->has_grid()) {
            return;
        }

        for (St idx = 0; idx < this->grid().storage_size(); ++idx) {
            auto node = this->grid().root_node_1d_storage_index(idx);
            if (is_ghost(node)) {
                fun(*node);
            }
        }
    }

    void for_each_root(FunConstNode fun) const {
        ASSERT(this->has_grid());
        if (!this->has_grid()) {
            return;
        }

        for (St idx = 0; idx < this->grid().storage_size(); ++idx) {
            auto node = this->grid().root_node_1d_storage_index(idx);
            if (is_ghost(node)) {
                fun(*node);
            }
        }
    }

    virtual bool is_ghost(const_pNode node) const {
        if (!this->has_grid() || node == nullptr) {
            return false;
        }
        if (!IsNodeInGrid<Grid>(*node, this->grid())) {
            return false;
        }

        const auto& root = node->find_root();
        auto indices = this->grid().storage_1d_idx_to_indices(root.root_xyz_idx());

        for (St d = 0; d < Dim; ++d) {
            Idx res = indices.value(d);
            if (res < 0) {
                return true;
            } else if (res >= this->grid().size(d)) {
                return true;
            }
        }
        return false;
    }

    virtual bool is_boundary(const_pNode node, const DirectionCode& dir) const {
        if (!IsValidFaceDirection<Dim>(dir) || node == nullptr) {
            return false;
        }
        if (!this->has_grid()
            || !IsNodeInGrid<Grid>(*node, this->grid())
            || is_ghost(node)) {
            return false;
        }

        const_pNode neighbor = this->grid().find_neighbor(node, dir);
        return neighbor != nullptr && is_ghost(neighbor);
    }

    virtual int boundary_id(
        const_pNode cnode,
        const_pNode gnode,
        const St& a,
        const St& ori) const
    {
        (void)cnode; //not used
        (void)ori;   //not used

        ASSERT(this->has_grid());
        ASSERT(gnode != nullptr);
        ASSERT(a < Dim);

        const auto& root = gnode->find_root();
        auto indices = this->grid().storage_1d_idx_to_indices(root.root_xyz_idx());
        Idx res = indices.value(a);
        if (res < 0) {
            return static_cast<int>(a * 2);
        } else if (res >= this->grid().size(a)) {
            return static_cast<int>(a * 2 + 1);
        }

        SHOULD_NOT_REACH;
        return 0;
    }
protected:
    static void _sync_boundary_node(const Node& interior, Node& ghost, DirectionCode dir) {
        if (interior.is_leaf()) {
            ghost.clear_children();
            return;
        }

        // Flip the normal bit at a face and all coordinate bits at a corner.
        for (St i = 0; i < Node::NumChildren; ++i) {
            const St j = i ^ HI(dir);
            if (!ghost.has_child(j)) {
                ghost.new_child(j);
            }
            auto& child = *ghost.child[j];
            if (IsOnDirection(i, dir) && interior.has_child(i)) {
                _sync_boundary_node(*interior.child[i], child, dir);
            } else {
                // Keep the full sibling set, including gaps in sparse trees.
                child.clear_children();
            }
        }
    }

};

}

#endif

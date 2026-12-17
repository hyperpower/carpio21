#ifndef _O_FIELD_HPP_
#define _O_FIELD_HPP_

#include "domain/base/base_field.hpp"
#include "domain/octree/octree_define.hpp"

#include <memory>
#include <stdexcept>
#include <utility>

namespace carpio {

struct OFieldTag : public OctreeTag, public FieldBaseTag {};

template<St DIM, class VT, class GRID, class GHOST, class ORDER>
class OField_ {
public:
    static constexpr St Dim = DIM;
    using Tag = OFieldTag;
    using DimTag = typename DimTagTraits_<Dim>::Type;
    using ValueType = VT;
    using ValueTag = typename _DataInitial_<VT>::ValueTag;
    using Grid = GRID;
    using Ghost = GHOST;
    using Order = ORDER;
    using Entity = typename Order::Entity;
    using cpNode = typename Grid::const_pNode;
    using spGrid = std::shared_ptr<Grid>;
    using spGhost = std::shared_ptr<Ghost>;
    using spOrder = std::shared_ptr<Order>;

    OField_(spGrid spg, spGhost spgh, spOrder spo)
        : _spgrid(std::move(spg)), _spghost(std::move(spgh)), _sporder(std::move(spo)) {}

    const Grid& grid() const { return *_spgrid; }
    const Ghost& ghost() const { return *_spghost; }
    const Order& order() const { return *_sporder; }
    spOrder sporder() const { return _sporder; }

    void _check_revision() const {
        if (_revision != order().revision()) {
            throw std::logic_error("Reset the field after rebuilding its order");
        }
    }

    St _index(const Entity& entity) const {
        _check_revision();
        return order().get_order(entity);
    }

protected:
    spGrid _spgrid;
    spGhost _spghost;
    spOrder _sporder;
    // Order revision used to initialize this field's storage.
    St _revision = 0;

    void _sync_revision() {
        _revision = order().revision();
    }

    void _check_index(St idx) const {
        _check_revision();
        if (idx >= order().size()) {
            throw std::out_of_range("Field index out of range");
        }
    }
};

}

#endif

#ifndef _O_FIELD_HPP_
#define _O_FIELD_HPP_

#include "domain/base/base_field.hpp"

#include <memory>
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
    using Index = typename Grid::const_pNode;
    using spGrid = std::shared_ptr<Grid>;
    using spGhost = std::shared_ptr<Ghost>;
    using spOrder = std::shared_ptr<Order>;

    OField_(spGrid spg, spGhost spgh, spOrder spo)
        : _spgrid(std::move(spg)), _spghost(std::move(spgh)), _sporder(std::move(spo)) {}

    const Grid& grid() const { return *_spgrid; }
    const Ghost& ghost() const { return *_spghost; }
    const Order& order() const { return *_sporder; }

protected:
    spGrid _spgrid;
    spGhost _spghost;
    spOrder _sporder;
};

}

#endif

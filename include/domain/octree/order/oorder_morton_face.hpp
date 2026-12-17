#ifndef _O_ORDER_MORTON_FACE_HPP_
#define _O_ORDER_MORTON_FACE_HPP_

#include "oorder_morton_center.hpp"
#include "domain/octree/grid/oface.hpp"

#include <array>
#include <limits>

namespace carpio {

template<class GRID, class GHOST>
class OOrderMorton_<GRID, GHOST, FaceTag>
    : public OOrderVector_<GRID, GHOST, FaceTag, OFace_<GRID>> {
public:
    using Base = OOrderVector_<GRID, GHOST, FaceTag, OFace_<GRID>>;
    using CenterOrder = OOrderMorton_<GRID, GHOST, CenterTag>;
    using spCenterOrder = std::shared_ptr<CenterOrder>;
    using Face = OFace_<GRID>;

    OOrderMorton_(spCenterOrder center, Axes axis)
        : Base(center ? center->spgrid() : nullptr, 
               center ? center->spghost() : nullptr),
               _center(center),
               _axis(axis) {
        if (!center || !this->_grid || !this->_ghost || static_cast<St>(axis) >= GRID::Dim) {
            throw std::invalid_argument("Face order requires a center order and a valid axis");
        }
        rebuild();
    }

    Axes axis() const { return _axis; }
    const CenterOrder& center_order() const { return *_center; }

    void rebuild() override {
        typename Base::OrderVector faces;
        std::vector<Slots> lookup(_center->size(), Slots{Invalid, Invalid});
        for (auto node : *_center) {
            auto& slots = lookup[_center->get_order(node)];
            for (const auto& local : this->grid().faces(node, _axis)) {
                const auto neighbor = local.neighbor();
                // CenterOrder excludes both physical ghosts and masked leaves.
                const bool boundary = local.is_boundary() || !neighbor->has_order_idx();
                Face face(node, neighbor, _axis, local.orientation(), boundary);
                if (!face.is_canonical()) continue;
                auto& slot = slots[face.orientation()];
                // Refined ghost leaves can split a boundary side into consecutive patches.
                if (slot == Invalid) slot = faces.size();
                faces.push_back(face);
            }
        }
        this->_ov.swap(faces);
        _lookup.swap(lookup);
        _center_revision = _center->revision();
        ++this->_revision;
    }

    St revision() const override {
        _check_valid();
        return this->_revision;
    }

    St get_order(const Face& face) const {
        _check_valid();
        if (face.axis() != _axis || !face.owner() || !face.neighbor()
            || (face.orientation() != _M_ && face.orientation() != _P_)) {
            throw std::invalid_argument("Invalid face for this axis");
        }
        const bool reverse = !face.is_canonical() && face.neighbor()->has_order_idx();
        const auto owner = reverse ? face.neighbor() : face.owner();
        const auto neighbor = reverse ? face.owner() : face.neighbor();
        const auto side = reverse ? Opposite(face.orientation()) : face.orientation();
        const St first = _lookup.at(_center->get_order(owner))[side];
        for (St i = first; i < this->_ov.size(); ++i) {
            const auto& stored = this->_ov[i];
            if (stored.owner() != owner || stored.orientation() != side) break;
            if (stored.neighbor() == neighbor) return i;
        }
        throw std::out_of_range("Face does not belong to this Morton order");
    }

private:
    using Slots = std::array<St, 2>;
    static constexpr St Invalid = std::numeric_limits<St>::max();
    spCenterOrder _center;
    Axes _axis;
    St _center_revision = 0;
    std::vector<Slots> _lookup;

    void _check_valid() const override {
        if (_center_revision != _center->revision()) {
            throw std::logic_error("Rebuild the face order after rebuilding its center order");
        }
    }
};

}

#endif

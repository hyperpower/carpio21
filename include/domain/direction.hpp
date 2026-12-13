#ifndef _DOMAIN_DIRECTION_HPP_
#define _DOMAIN_DIRECTION_HPP_

#include "domain/octree/direction_code.hpp"
#include <array>
#include <stdexcept>

namespace carpio {

// Each axis can be negative, inactive, or positive. Code zero is the center.
template<St DIM>
struct Direction {
    static_assert(DIM >= 1 && DIM <= 3, "Direction supports dimensions 1 through 3");
    using Code = DirectionCode;

    std::array<Orientation, DIM> orientations;

    constexpr Direction() : orientations{} {
        orientations.fill(_C_);
    }

    constexpr explicit Direction(Orientation x) : Direction() {
        orientations[_X_] = x;
    }

    constexpr Direction(Orientation x, Orientation y) requires (DIM >= 2)
        : Direction(x) {
        orientations[_Y_] = y;
    }

    constexpr Direction(Orientation x, Orientation y, Orientation z) requires (DIM == 3)
        : orientations{x, y, z} {}

    explicit Direction(Code code) {
        if (code != 0 && !IsValidNeighborDirection<DIM>(code)) {
            throw std::invalid_argument("Direction code is invalid for this dimension.");
        }
        for (auto axis : ArrAxes<DIM>()) {
            orientations[axis] = ToOrientation(code, axis);
        }
    }

    constexpr Orientation orientation(Axes axis) const {
        return St(axis) < DIM ? orientations[axis] : _C_;
    }

    constexpr St count() const {
        St active = 0;
        for (auto side : orientations) {
            active += side != _C_;
        }
        return active;
    }

    constexpr bool is_center() const { return count() == 0; }
    constexpr bool is_face() const { return count() == 1; }
    constexpr bool is_corner() const { return count() == (DIM == 1 ? 1 : 2); }
    constexpr bool is_vertex() const { return count() == DIM; }

    constexpr bool is_valid_in_dim(St dim) const {
        if (dim < 1 || dim > 3) {
            return false;
        }
        for (St i = dim; i < orientations.size(); ++i) {
            if (orientations[i] != _C_) {
                return false;
            }
        }
        return true;
    }

    operator Code() const {
        Code code = 0;
        for (auto axis : ArrAxes<DIM>()) {
            const auto side = orientation(axis);
            if (side != _C_) {
                code |= ToFaceDirection(side, axis);
            }
        }
        return code;
    }

    std::string to_string() const {
        return is_center() ? "C" : ToString(static_cast<Code>(*this));
    }
};

struct FaceDirection {

    typedef DirectionCode Code;

    Orientation orientation;
    Axes axes;

    FaceDirection() : orientation(_P_), axes(_X_) {}

    FaceDirection(const Code& c) {
        ASSERT(IsFaceDirection(c));
        FaceDirectionToOrientationAndAxes(c, orientation, axes);
    }

    operator Code() const { 
        return ToFaceDirection(orientation, axes);
    }

    std::string to_string() const {
        return ToString(static_cast<Code>(*this));
    }

    bool is_valid_in_dim(const St& dim) const {
        return St(axes) < dim && orientation != _C_;
    }
};

struct CornerDirection {

    typedef DirectionCode Code;

    std::array<Orientation, 2> orientations;
    std::array<Axes, 2> axes;

    CornerDirection() {
        for (St i = 0; i < 2; ++i) {
            orientations[i] = _P_;
            axes[i] = ArrAxes<2>()[i];
        }
    }

    CornerDirection(const Code& c) {
        ASSERT(IsCornerDirection(c));
        CornerDirectionToOrientationAndAxes(
            c,
            orientations[0], axes[0],
            orientations[1], axes[1]);
    }

    CornerDirection(const Axes& a1,const Orientation& o1,
                    const Axes& a2,const Orientation& o2) {
        ASSERT(o1 != _C_);
        ASSERT(o2 != _C_);
        orientations[0] = o1;
        axes[0] = a1;
        orientations[1] = o2;
        axes[1] = a2;
    }

    operator Code() const { 
        return ToCornerDirection(
            orientations[0], axes[0],
            orientations[1], axes[1]);
    }

    std::string to_string() const {
        return ToString(static_cast<Code>(*this));
    }

    Axes axes_first() const {
        return axes[0];
    }

    Axes axes_second() const {
        return axes[1];
    }
    
    Orientation orientation_first() const {
        return orientations[0];
    }

    Orientation orientation_second() const {
        return orientations[1];
    }

    Orientation orientation(const Axes& a) const {
        if (a == axes[0]) {
            return orientations[0];
        } else if (a == axes[1]) {
            return orientations[1];
        }
        SHOULD_NOT_REACH;
        return _P_;
    }

    bool is_valid_in_dim(const St& dim) const {
        return St(axes[0]) < dim && St(axes[1]) < dim
            && orientations[0] != _C_ && orientations[1] != _C_;
    }
};

struct VertexDirection {

    typedef DirectionCode Code;

    std::array<Orientation, 3> orientations;

    VertexDirection() {
        for (St i = 0; i < 3; ++i) {
            orientations[i] = _P_;
        }
    }

    VertexDirection(const Code& c) {
        ASSERT(IsVertexDirection(c));
        orientations[0] = ToOrientation(c, _X_);
        orientations[1] = ToOrientation(c, _Y_);
        orientations[2] = ToOrientation(c, _Z_);
    }

    operator Code() const {
        return ToDirectionCode(orientations[0], orientations[1], orientations[2]);
    }

    std::string to_string() const {
        return ToString(static_cast<Code>(*this));
    }

    Axes axes_first() const {
        return _X_;
    }

    Axes axes_second() const {
        return _Y_;
    }

    Axes axes_third() const {
        return _Z_;
    }

    Orientation orientation_first() const {
        return orientations[0];
    }

    Orientation orientation_second() const {
        return orientations[1];
    }

    Orientation orientation_third() const {
        return orientations[2];
    }

    Orientation orientation(const Axes& a) const {
        switch (a) {
        case _X_:
            return orientations[0];
        case _Y_:
            return orientations[1];
        case _Z_:
            return orientations[2];
        }
        SHOULD_NOT_REACH;
        return _P_;
    }

    bool is_valid_in_dim(const St& dim) const {
        return St(_Z_) < dim
            && orientations[0] != _C_
            && orientations[1] != _C_
            && orientations[2] != _C_;
    }

};


}

#endif

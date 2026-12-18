#ifndef _O_DEFINE_HPP
#define _O_DEFINE_HPP

#include "domain/direction.hpp"

namespace carpio {

/// Select root cells by their position in the background grid.
enum class OGridRootIteratorType {
    INTERIOR,  ///< Exclude the padded storage layer.
    GHOST,     ///< Only the padded storage layer.
    ALL        ///< Include every stored root.
};

/// Select nodes in subtree preorder. Levels are absolute Morton levels.
enum class ONodeIteratorType {
    ALL,            ///< Include the starting node and all descendants.
    LEAF,           ///< Nodes without children.
    INTERNAL,       ///< Nodes with at least one child.
    CHILD,          ///< Existing direct children of the starting node.
    LEVEL,          ///< Nodes exactly at the requested level.
    TRUNCATED_LEAF  ///< Leaves above the cutoff and all nodes at the cutoff.
};

inline Axes OrthogonalAxis2D(const Axes& a) {
	ASSERT(a != _Z_);
	return a == _X_ ? _Y_ : _X_;
}

inline Axes OrthogonalAxis1(const Axes& a) {
	switch (a) {
	case _X_: {
		return _Y_;
	}
	case _Y_: {
		return _Z_;
	}
	case _Z_: {
		return _X_;
	}
	default: {
		SHOULD_NOT_REACH;
		return _X_;
	}
	}
}
inline Axes OrthogonalAxis2(const Axes& a) {
	switch (a) {
	case _X_: {
		return _Z_;
	}
	case _Y_: {
		return _X_;
	}
	case _Z_: {
		return _Y_;
	}
	default: {
		SHOULD_NOT_REACH;
		return _X_;
	}
	}
}
}

#endif

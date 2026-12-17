#ifndef _O_NODE_H_
#define _O_NODE_H_

//#include "../typedefine.hpp"
#include "domain/octree/octree_define.hpp"
#include "ocell.hpp"
#include "onode_iterator.hpp"
#include "domain/octree/order/morton_code.hpp"
#include <functional>
#include <limits>
#include <ranges>

#include <math.h>

namespace carpio {

struct ONodeTag:  public OctreeTag{};

    //=========================
    //   y
    //   |
    //   ---------------
    //   |  PM  |  PP  |
    //   |  2   |  3   |
    //   |  WN  |  NE  |
    //   ---------------
    //   |  SW  |  SE  |
    //   |  0   |  1   |
    //   |  MM  |  MP  |
    //   ------------------->x
    //
    //   ---------------  ---------------
    //   |  MPM |  MPP |  |  PPM |  PPP |
    //   |  2   |  3   |  |  6   |  7   |
    //   |  WNB |  NEB |  |  WNF |  NEF |
    //   ---------------  ---------------
    //   |  SWB |  SEB |  |  SWP |  SEP |
    //   |  0   |  1   |  |  4   |  5   |
    //   |  MMM |  MMP |  |  PMM |  PMP |
    //   ---------------  ---------------
    //=========================
template<St DIM>
struct ONodeIdx{
    static_assert(DIM >= 1 && DIM <= 3, "ONodeIdx only supports dimensions 1, 2, and 3");
};

template<>
struct ONodeIdx<1>{
    //1D
    static const St _M_ = 0;
    static const St _P_ = 1;
};

template<>
struct ONodeIdx<2>{
    //2D
    static const St _MM_ = 0; //00
    static const St _MP_ = 1; //01
    static const St _PM_ = 2; //10
    static const St _PP_ = 3; //11
};

template<>
struct ONodeIdx<3>{
    // 3D
    static const St _MMM_ = 0;
    static const St _MMP_ = 1;
    static const St _MPM_ = 2;
    static const St _MPP_ = 3;
    static const St _PMM_ = 4;
    static const St _PMP_ = 5;
    static const St _PPM_ = 6;
    static const St _PPP_ = 7;
};

inline bool IsXP(St i) {
    ASSERT(i >= 0 && i < 8);
    return (i | 6) == 7;
}

inline bool IsXM(St i) {
    ASSERT(i >= 0 && i < 8);
    return (i | 6) == 6;
}

inline bool IsYP(St i) {
    ASSERT(i >= 0 && i < 8);
    return (i | 5) == 7;
}

inline bool IsYM(St i) {
    ASSERT(i >= 0 && i < 8);
    return (i | 5) == 5;
}

inline bool IsZP(St i) {
    ASSERT(i >= 0 && i < 8);
    return (i | 3) == 7;
}

inline bool IsZM(St i) {
    ASSERT(i >= 0 && i < 8);
    return (i | 3) == 3;
}

inline bool IsOnDirection(St i, const DirectionCode& dir) {
    ASSERT(i >= 0 && i < 8);
    unsigned short hi = HI(dir);
    unsigned short lo = LO(dir);
    return (hi & i) == (hi & lo);
}

inline unsigned short OnDirectionMask(St i, const DirectionCode& dir) {
    ASSERT(i >= 0 && i < 8);
    const unsigned short hi = HI(dir);
    const unsigned short lo = LO(dir);
    unsigned short res = 0;
    for (St a = 0; a < 3; ++a) {
        const unsigned short bit = 1 << a;
        if ((hi & bit) != 0 && (i & bit) == (lo & bit)) {
            res |= bit;
        }
    }
    return res;
}

inline DirectionCode ToDirectionCode(
        const unsigned short mask,
        const DirectionCode& dir) {
    ASSERT(mask > 0 && mask < 8);
    return (mask << 3) | (LO(dir) & mask);
}


template<typename DATA, typename CELL, St DIM>
class ONode_ {
public:
    static const St Dim = DIM;
    static const St NumFaces = DIM + DIM;
    static const St NumVertexes = (DIM == 3) ? 8 : (DIM + DIM);
    static const St NumNeighbors = NumNeighborDirections<DIM>();
    static const St NumChildren = NumVertexes;
    static constexpr St InvalidIdx = std::numeric_limits<St>::max();

    typedef ONodeIdx<DIM> Idx;

    typedef ONode_<DATA, CELL, DIM> Self;
    typedef ONode_<DATA, CELL, DIM> *pSelf;
    typedef typename DimTagTraits_<Dim>::Type DimTag;
    typedef ONodeTag Tag;

    typedef CELL Cell;
    typedef Cell *pCell;
    typedef const Cell* const_pCell;
    typedef Cell& ref_Cell;
    typedef const Cell& const_ref_Cell;

    typedef DATA  Data;
    typedef Data *pData;
    typedef const Data* const_pData;
    typedef Data& ref_Data;
    typedef const Data& const_ref_Data;

    typedef Self Node;
    typedef Self *pNode;
    typedef const Self const_Node;
    typedef const Self* const_pNode;
    typedef Self& ref_Node;
    typedef const Self& const_ref_Node;
    typedef std::function<void(ref_Node)> FunNode;
    typedef std::function<void(const_ref_Node)> FunConstNode;
    typedef ONodeIterator_<Node, pNode, Node&> iterator;
    typedef ONodeIterator_<Node, const_pNode, const Node&> const_iterator;
    typedef MortonCode_<DIM> MortonCode;

protected:
    MortonCode _code;
    St _root_xyz_idx;
    St _order_idx = InvalidIdx;
public:
    pNode father;
    pNode child[NumChildren];
    pNode neighbor[NumNeighbors];
    Cell cell;
    Data data;

public:
    /*
     *  constructor
     */
    ONode_() :
        _code(),
        _root_xyz_idx(0),
        father(nullptr),
        cell(),
        data()
    {
        for (St i = 0; i < NumChildren; ++i) {
            child[i] = nullptr;
        }
        for (St i = 0; i < NumNeighbors; ++i) {
            neighbor[i] = nullptr;
        }
    }

    ONode_(St idx, pNode f, const Cell& c, const Data& d) :
        _code(),
        _root_xyz_idx(f == nullptr ? 0 : f->_root_xyz_idx),
        father(f),
        cell(c),
        data(d)
    {
        ASSERT(idx < NumChildren);
        for (St i = 0; i < NumChildren; ++i) {
            child[i] = nullptr;
        }
        for (St i = 0; i < NumNeighbors; ++i) {
            neighbor[i] = nullptr;
        }
        if (f != nullptr) {
            _code = f->_code;
            _code.append(idx);
        }
    }

    /*
     *  destructor
     */

    ~ONode_() {
        clear_children();
    }

    ONode_(const Self& s) :
        _code(s._code),
        _root_xyz_idx(s._root_xyz_idx),
        father(nullptr),
        cell(s.cell),
        data(s.data)
    {
        for (St i = 0; i < NumChildren; ++i) {
            child[i] = nullptr;
        }
        for (St i = 0; i < NumNeighbors; ++i) {
            neighbor[i] = nullptr;
        }
        for (St i = 0; i < NumChildren; ++i) {
            if (s.child[i] != nullptr) {
                set_child(i, new Node(*s.child[i]));
            }
        }
    }

    Self& operator=(const Self& s) {
        if (this == &s) {
            return *this;
        }

        clear_children();
        _code = s._code;
        _root_xyz_idx = s._root_xyz_idx;
        reset_order_idx();
        father = nullptr;
        cell   = s.cell;
        data   = s.data;
        for (St i = 0; i < NumNeighbors; ++i) {
            neighbor[i] = nullptr;
        }
        for (St i = 0; i < NumChildren; ++i) {
            if (s.child[i] != nullptr) {
                set_child(i, new Node(*s.child[i]));
            }
        }
        return *this;
    }

    St root_xyz_idx() const {
        return _root_xyz_idx;
    }

    St order_idx() const {
        return _order_idx;
    }

    void set_order_idx(St idx) {
        _order_idx = idx;
    }

    bool has_order_idx() const {
        return _order_idx != InvalidIdx;
    }

    void reset_order_idx() {
        _order_idx = InvalidIdx;
    }

    St level() const {
        return _code.level();
    }

    typename MortonCode::Code code() const {
        return _code.code();
    }

    St idx() const {
        return level() == 0 ? 0 : _code.child_at(level() - 1);
    }

    iterator begin() {
        return iterator(this, this);
    }

    iterator end() {
        return iterator(this, nullptr);
    }

    const_iterator begin() const {
        return const_iterator(this, this);
    }

    const_iterator end() const {
        return const_iterator(this, nullptr);
    }

    const_iterator cbegin() const {
        return const_iterator(this, this);
    }

    const_iterator cend() const {
        return const_iterator(this, nullptr);
    }

    auto nodes(ONodeIteratorType type = ONodeIteratorType::ALL,
               std::optional<St> level = std::nullopt) {
        return std::ranges::subrange(iterator(this, this, type, level),
                                     iterator(this, nullptr, type, level));
    }

    auto nodes(ONodeIteratorType type = ONodeIteratorType::ALL,
               std::optional<St> level = std::nullopt) const {
        return std::ranges::subrange(const_iterator(this, this, type, level),
                                     const_iterator(this, nullptr, type, level));
    }

    void for_each(FunNode fun) {
        for (auto& node : *this) {
            fun(node);
        }
    }

    void for_each(FunConstNode fun) const {
        for (const auto& node : *this) {
            fun(node);
        }
    }

    void set_root_xyz_idx(St idx) {
        _root_xyz_idx = idx;
        for (St i = 0; i < NumChildren; ++i) {
            if (child[i] != nullptr) {
                child[i]->set_root_xyz_idx(idx);
            }
        }
    }

    /*
     *  child
     */
    inline bool has_child() const {
        for (St i = 0; i < this->NumChildren; ++i) {
            if (this->child[i] != nullptr) {
                return true;
            }
        }
        return false;
    }
    inline bool has_child(St idx) const {
        ASSERT(idx < this->NumChildren);
        if (this->child[idx] != nullptr) {
            return true;
        }
        return false;
    }

    inline bool is_leaf() const {
        return !has_child();
    }

    inline bool is_root() const {
        if (this->father == nullptr) {
            return true;
        } else {
            return false;
        }
    }

    inline bool is_full_child() const {
        bool res = this->child[0] != nullptr;
        for (St i = 1; i < this->NumChildren; ++i) {
            res = res && (this->child[i] != nullptr);
        }
        return res;
    }

    void clear_children() {
        for (St i = 0; i < NumChildren; ++i) {
            delete child[i];
            child[i] = nullptr;
        }
    }

    void delete_child(St idx) {
        ASSERT(idx < NumChildren);
        delete child[idx];
        child[idx] = nullptr;
    }

    void set_child(St idx, pNode pn) {
        ASSERT(idx < NumChildren);
        delete_child(idx);
        child[idx] = pn;
        if (pn != nullptr) {
            reset_order_idx();
            pn->father = this;
            pn->_reset_code_from_parent(idx);
            pn->set_root_xyz_idx(this->_root_xyz_idx);
        }
    }

    void new_child(St idx) {
        ASSERT(idx < NumChildren);
        set_child(idx, new Node(idx, this, MakeSubCell(cell, idx), data));
    }

    void new_full_children() {
        for (St i = 0; i < NumChildren; ++i) {
            new_child(i);
        }
    }

    pNode find_neighbor(const DirectionCode& d) {
        return const_cast<pNode>(
            static_cast<const Self*>(this)->find_neighbor(d));
    }

    const_pNode find_neighbor(const DirectionCode& d) const {
        return find_neighbor(d, [](const_pNode root, DirectionCode dir) {
            return root->get_neighbor(dir);
        });
    }

    // Only the root lookup depends on whether grid links have been built.
    template<class RootLookup>
    const_pNode find_neighbor(const DirectionCode& d, const RootLookup& lookup) const {
        if (!IsValidNeighborDirection<Dim>(d)) {
            return nullptr;
        }
        return _find_neighbor(this, d, lookup);
    }

    pNode get_neighbor(const DirectionCode& d) {
        return const_cast<pNode>(
            static_cast<const Self*>(this)->get_neighbor(d));
    }

    const_pNode get_neighbor(const DirectionCode& d) const {
        if (!IsValidNeighborDirection<Dim>(d)) {
            return nullptr;
        }
        return neighbor[NeighborDirectionInOrder<Dim>(d)];
    }

    void connect_neighbors() {
        for (St n = 0; n < NumNeighbors; ++n) {
            const DirectionCode d = NeighborDirectionInOrder<Dim>(n);
            neighbor[n] = find_neighbor(d);
        }
    }

    ref_Node find_root() {
        return const_cast<ref_Node>(
            static_cast<const Self*>(this)->find_root());
    }

    const_ref_Node find_root() const {
        const_pNode res = this;
        while (res->father != nullptr) {
            res = res->father;
        }
        return *res;
    }

    /*
     *  height
     */
    St height() const {
        if (this->is_leaf()) {
            return 0;
        } else {
            St res = 0;
            for (St i = 0; i < this->NumChildren; ++i) {
                if (this->child[i] != nullptr) {
                    res = std::max(res, this->child[i]->height());
                }
            }
            return res + 1;
        }
    }


protected:
    template<class RootLookup>
    const_pNode _find_neighbor(const_pNode pnode, const DirectionCode& d,
                               const RootLookup& lookup) const {
        ASSERT(pnode != nullptr);
        ASSERT(IsValidNeighborDirection<Dim>(d));
        if (pnode->is_root()) {
            return lookup(pnode, d);
        }

        const St mask = HI(d);
        const St node_idx = pnode->idx();
        const St neighbor_child_idx = node_idx ^ mask;
        const unsigned short coarse_mask = OnDirectionMask(node_idx, d);
        if (coarse_mask == 0) {
            return pnode->father->child[neighbor_child_idx];
        }

        const_pNode coarse_neighbor = _find_neighbor(
            pnode->father, ToDirectionCode(coarse_mask, d), lookup);
        if (coarse_neighbor == nullptr) {
            return nullptr;
        }
        if (coarse_neighbor->level() < pnode->father->level()) {
            return coarse_neighbor;
        }

        const_pNode fine_neighbor = coarse_neighbor->child[neighbor_child_idx];
        return fine_neighbor == nullptr ? coarse_neighbor : fine_neighbor;
    }

    void _reset_code_from_parent(St idx) {
        ASSERT(idx < NumChildren);
        ASSERT(father != nullptr);

        reset_order_idx();
        _code = father->_code;
        _code.append(idx);
        for (St i = 0; i < NumChildren; ++i) {
            if (child[i] != nullptr) {
                child[i]->father = this;
                child[i]->_reset_code_from_parent(i);
            }
        }
    }
	
};


}

#endif

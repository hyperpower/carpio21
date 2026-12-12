#ifndef _INTERSECTION_TWO_SEGMENTS_HPP_
#define _INTERSECTION_TWO_SEGMENTS_HPP_

#include "geometry/geometry_define.hpp"
#include "geometry/objects/basic/point.hpp"
#include "geometry/objects/basic/segment.hpp"
#include "algebra/array/array_list.hpp"
#include "boolean_base.hpp"

#include <memory>
#include <iterator>

namespace carpio {

inline std::string ToString(IntersectionTypeSS ss){
    switch(ss){
        case _SS_NO_       :  return "NO";       break;
        case _SS_CONNECT_  :  return "CONNECT";  break;
        case _SS_TOUCH_    :  return "TOUCH";    break;
        case _SS_OVERLAP_  :  return "OVERLAP";  break;
        case _SS_SAME_     :  return "SAME";     break;
        case _SS_INTERSECT_:  return "INTERSECT";break;
        case _SS_INVALID_  :  return "INVALID";  break;
    }
    return "ERROR IntersectionType";
}

inline IntersectionTypeSS ToIntersectionTypeSS(int a){
    switch(a){
        case 0 : return _SS_NO_       ; break;
        case 1 : return _SS_CONNECT_  ; break;
        case 2 : return _SS_TOUCH_    ; break;
        case 3 : return _SS_OVERLAP_  ; break;
        case 4 : return _SS_SAME_     ; break;
        case 5 : return _SS_INTERSECT_; break;
        case -1: return _SS_INVALID_;   break;
    }
    SHOULD_NOT_REACH;
    return _SS_NO_;
}

static const short _SS_ERROR_   = -2;
static const short _SS_FURTHER_ = -1;

static const short _SSTYPE[7][7] = {
    // -1 further predicate
    // -2 error
    {_SS_OVERLAP_, _SS_TOUCH_,   _SS_TOUCH_,   _SS_OVERLAP_, _SS_OVERLAP_, _SS_OVERLAP_, _SS_OVERLAP_ },
    {_SS_TOUCH_,   _SS_NO_,      _SS_FURTHER_, _SS_CONNECT_, _SS_CONNECT_, _SS_NO_,      _SS_NO_      },
    {_SS_TOUCH_,   _SS_FURTHER_, _SS_NO_,      _SS_CONNECT_, _SS_CONNECT_, _SS_NO_,      _SS_NO_      },
    {_SS_OVERLAP_, _SS_CONNECT_, _SS_CONNECT_, _SS_ERROR_,   _SS_SAME_,    _SS_CONNECT_, _SS_OVERLAP_ },
    {_SS_OVERLAP_, _SS_CONNECT_, _SS_CONNECT_, _SS_SAME_,    _SS_ERROR_,   _SS_OVERLAP_, _SS_CONNECT_ },
    {_SS_OVERLAP_, _SS_NO_,      _SS_NO_,      _SS_CONNECT_, _SS_OVERLAP_, _SS_NO_,      _SS_OVERLAP_ },
    {_SS_OVERLAP_, _SS_NO_,      _SS_NO_,      _SS_OVERLAP_, _SS_CONNECT_, _SS_OVERLAP_, _SS_NO_      }
};


template<class NUM>
inline void _AssertSegmentIntersectionDenomNonZero(const NUM& denom) {
    if constexpr (std::is_floating_point<NUM>::value) {
        ASSERT(!IsZero(denom));
    } else {
        ASSERT(denom != NUM(0));
    }
}

template<class VEC>
inline VEC CalSegmentsIntersection(const VEC& s1s, const VEC& s1e,
                                   const VEC& s2s, const VEC& s2e){
        ASSERT(VEC::Dim == 2);
        typedef typename VEC::value_type Cvt;
        const Cvt rx = s1e[0] - s1s[0];
        const Cvt ry = s1e[1] - s1s[1];
        const Cvt sx = s2e[0] - s2s[0];
        const Cvt sy = s2e[1] - s2s[1];
        const Cvt qx = s2s[0] - s1s[0];
        const Cvt qy = s2s[1] - s1s[1];
        const Cvt denom = Cross2(rx, ry, sx, sy);
        _AssertSegmentIntersectionDenomNonZero(denom);

        const Cvt t = Cross2(qx, qy, sx, sy) / denom;
        return VEC{s1s[0] + t * rx, s1s[1] + t * ry};
}
template<class VEC> // s1s = {0,0}
inline VEC CalSegmentsIntersection(const VEC& s1e,
                                   const VEC& s2s, 
                                   const VEC& s2e){
        ASSERT(VEC::Dim == 2);
        typedef typename VEC::value_type Cvt;
        const Cvt rx = s1e[0];
        const Cvt ry = s1e[1];
        const Cvt sx = s2e[0] - s2s[0];
        const Cvt sy = s2e[1] - s2s[1];
        const Cvt denom = Cross2(rx, ry, sx, sy);
        _AssertSegmentIntersectionDenomNonZero(denom);

        const Cvt t = Cross2(s2s[0], s2s[1], sx, sy) / denom;
        return VEC{t * rx, t * ry};
}

template<class GEO1, class GEO2>
class IntersectionResultImplement_<GEO1, GEO2, SegmentTag, SegmentTag>{
public:
    typedef GEO1 Geo1;
    typedef GEO2 Geo2;
    static_assert(
        std::is_same<Geo1, Geo2>::value,
        "IntersectionResultImplement_ for segment-segment currently requires GEO1 and GEO2 to be the same type.");
    typedef typename GEO1::Point Point;
    typedef IntersectionResultImplement_<GEO1, GEO2, SegmentTag, SegmentTag> Self;
    typedef const GEO1* cpGeo;
    typedef std::list<cpGeo> ListcpGeo;

    IntersectionTypeSS type;
    Point point;
    ListcpGeo list;

    IntersectionResultImplement_(): type(_SS_INVALID_){}
    
    IntersectionResultImplement_(const Point& p): 
        type(_SS_INVALID_), point(p){}
    
    IntersectionResultImplement_(const Geo1& g1, const Geo2& g2, IntersectionTypeSS t):type(t){
        list.push_back(&g1);
        list.push_back(&g2);
    }

    void geo1(const Geo1& g){
        auto it = list.begin();
        (*it) = &g;
    }
    void geo2(const Geo1& g){
        auto it = list.begin();
        std::advance(it, 1);
        (*it) = &g;
    }

    void add(const Geo1& g){
        list.emplace_back(&g);
    }
    void add(cpGeo pg){
        list.emplace_back(pg);
    }
    template<class CONTAINER, 
            typename std::enable_if<
                IsContainer<CONTAINER>::value
            &&  std::is_same<typename CONTAINER::value_type, cpGeo>::value 
        , bool>::type = true>
    void add(const CONTAINER& con){
        list.insert(list.end(), con.begin(), con.end());
    }
    
    void show() const{
        auto it = list.begin();
        std::cout << "Seg1 : " << *(*it) << std::endl;
        it++;
        std::cout << "Seg2 : " << *(*it) << std::endl;
        if(list.size() > 2){
            std::cout << "Multi Segments (" << list.size() <<") Intersect" << std::endl;
        }else{
            auto tss = ToIntersectionTypeSS(type);
            std::cout << "Type : " << ToString(tss) << std::endl;
        }
        std::cout << "Point: " << point << std::endl;
    }
};

// Replace  IntersectionPairSS_
template<class GEO1, class GEO2>
class IntersectionImplement_<GEO1, GEO2, SegmentTag, SegmentTag>{
public:
    // static const St Dim = DIM;
    typedef typename GEO1::Point Point;
    typedef typename Point::coord_value_type Cvt;
    typedef Box_<Cvt, Point::Dim> Box;
    // typedef Segment_<TYPE, DIM> Segment;
    // typedef TYPE Vt;
    typedef IntersectionResultImplement_<GEO1, GEO2, SegmentTag, SegmentTag> Result;

    typedef const Point& crPoint;
    typedef const Point* cpPoint;
protected:
    std::array<cpPoint, 4> _arrp; //pPoint list
    std::array<int, 4>     _position;      //point position
    bool _check_box_intersection;

    Result _res;
public:
    IntersectionImplement_(
            const Point& p1,
            const Point& p2,
            const Point& p3,
            const Point& p4,
            bool check_box_intersection = true):
            _check_box_intersection(check_box_intersection){
        _arrp[0] = &p1;
        _arrp[1] = &p2;
        _arrp[2] = &p3;
        _arrp[3] = &p4;
        _position.fill(-1);
        _initialize_relation();
    }
    IntersectionImplement_(
            const GEO1& seg1,
            const GEO2& seg2,
            bool check_box_intersection = true
            ):_check_box_intersection(check_box_intersection),
              _res(seg1, seg2, _SS_INVALID_){
        _arrp[0] = &(seg1.ps());
        _arrp[1] = &(seg1.pe());
        _arrp[2] = &(seg2.ps());
        _arrp[3] = &(seg2.pe());
        _position.fill(-1);
        _initialize_relation();
    }
    void set_check_box_intersection(bool enabled){
        _check_box_intersection = enabled;
        _position.fill(-1);
        _res.type = _SS_INVALID_;
        _initialize_relation();
    }
    bool check_box_intersection() const{
        return _check_box_intersection;
    }
    IntersectionTypeSS cal_intersection_type(){
        if (_res.type != _SS_INVALID_) {
            return _res.type;
        }
        if(_position[1] > -1){
            short t1 = _get_ss_type1();
            if(t1 == _SS_FURTHER_) { // type is further
                short t2 = _get_ss_type2();
                if(t2 == _SS_FURTHER_){
                    _res.type = _SS_INTERSECT_;
                }else{
                    _res.type = ToIntersectionTypeSS(t2);
                }
            }else{
                _res.type = ToIntersectionTypeSS(t1);
            }
        }else{
            _res.type = _SS_NO_;
        }
        return _res.type;
    }
    // normal intersection
    Point cal_intersection_point(){
        // The intersection type must be _SS_INTERSECT_
        ASSERT(Point::Dim == 2);
        ASSERT(this->cal_intersection_type() == _SS_INTERSECT_);
        return CalSegmentsIntersection((*(_arrp[0])), (*(_arrp[1])), (*(_arrp[2])),(*(_arrp[3])));
    }

    Result execute(){
        this->_res.type = this->cal_intersection_type();
        if(this->_res.type == _SS_INTERSECT_){
            this->_res.point = cal_intersection_point();
        }
        if(this->_res.type == _SS_TOUCH_ || this->_res.type ==_SS_OVERLAP_) {
            for(St i = 0; i<4; i++){
                if(this->point_position(i) == _PS_IN_){
                    this->_res.point = *(this->_arrp[i]);
                    break;
                }
            }
        }
        if(this->_res.type == _SS_CONNECT_){
            for(St i = 0; i<4; i++){
                auto pos = this->point_position(i);
                if(pos == _PS_ON_START_ || pos == _PS_ON_END_){
                    this->_res.point = *(this->_arrp[i]);
                    break;
                }
            }
        }
        if(this->_res.type == _SS_SAME_){
            this->_res.point = *(this->_arrp[0]);
        }

        return this->_res;
    }


    PointToSegmentPosition point_position(St idx){
        ASSERT(idx >= 0 && idx < 4);
        // 0 start of seg1
        // 1 end   of seg1
        // 2 start of seg2
        // 3 end   of seg2
        if((idx == 0 || idx == 1) && (_position[idx] == -1)){
            _get_relation();
        }
        if((idx == 2 || idx == 3) && (_position[idx] == -1)){
            _position[2] = ClassifyPointToSegment(*(_arrp[0]), *(_arrp[1]), *(_arrp[2]));
            _position[3] = ClassifyPointToSegment(*(_arrp[0]), *(_arrp[1]), *(_arrp[3]));
        }
        return ToPointToSegmentPosition(_position[idx]);
    }
protected:
    short _get_ss_type1(){ // seg1 to seg2
        short t = _SSTYPE[_position[0]][_position[1]];
        ASSERT(t != _SS_ERROR_);
        return t;
    }

    short _get_ss_type2() { // seg2 to seg1
        short t = _SSTYPE[_position[2]][_position[3]];
        ASSERT(t != _SS_ERROR_);
        return t;
    }
    bool _is_box_in_on(){
        ASSERT(Point::Dim == 2);
        const Point& p0 = *(_arrp[0]);
        const Point& p1 = *(_arrp[1]);
        const Point& p2 = *(_arrp[2]);
        const Point& p3 = *(_arrp[3]);

        const auto min1x = (p0.x() < p1.x()) ? p0.x() : p1.x();
        const auto max1x = (p0.x() < p1.x()) ? p1.x() : p0.x();
        const auto min1y = (p0.y() < p1.y()) ? p0.y() : p1.y();
        const auto max1y = (p0.y() < p1.y()) ? p1.y() : p0.y();
        const auto min2x = (p2.x() < p3.x()) ? p2.x() : p3.x();
        const auto max2x = (p2.x() < p3.x()) ? p3.x() : p2.x();
        const auto min2y = (p2.y() < p3.y()) ? p2.y() : p3.y();
        const auto max2y = (p2.y() < p3.y()) ? p3.y() : p2.y();

        return !(max1x < min2x || max2x < min1x
              || max1y < min2y || max2y < min1y);
    }
    void _initialize_relation(){
        if (!_check_box_intersection || _is_box_in_on()) {
            _get_relation();
        }
    }
    void _get_relation(){
        _position[0] = ClassifyPointToSegment(*(_arrp[2]), *(_arrp[3]), *(_arrp[0]));
        _position[1] = ClassifyPointToSegment(*(_arrp[2]), *(_arrp[3]), *(_arrp[1]));
        if(_get_ss_type1() == _SS_FURTHER_){
            _position[2] = ClassifyPointToSegment(*(_arrp[0]), *(_arrp[1]), *(_arrp[2]));
            _position[3] = ClassifyPointToSegment(*(_arrp[0]), *(_arrp[1]), *(_arrp[3]));
        }
    }

};

}

#endif

#ifndef _BLAS_0_HPP_
#define _BLAS_0_HPP_

#include "type_define.hpp"

#include <stddef.h>
#include <stdio.h>
#include <iostream>
#ifdef OPENMP
#include <omp.h>
#endif
// #ifdef __x86_64__
// #include <immintrin.h>
// #elif defined(__arm64__)
// #include <arm_neon.h>
// #endif

namespace carpio {

// Call worksharing loops collectively with shared buffers inside a parallel region.
// Outside a parallel region, the calling thread processes the entire range.

template<typename ST, typename VT>
void Assign(const ST& n, VT*, const VT&);

template<typename ST, typename VT>
void AddEqual(     const ST& , VT*, const VT*);
template<typename ST, typename VT>
void AddEqual(     const ST& , VT*, const VT&);
template<typename ST, typename VT, typename VT2>
void AddEqual(     const ST& , VT*, const VT2*);
// template<typename ST, typename VT, typename VT2>
// void AddEqual(     const ST& , VT*, const VT2&);

template<typename ST, typename VT>
void MinusEqual(   const ST& , VT*, const VT*);
template<typename ST, typename VT>
void MinusEqual(   const ST& , VT*, const VT&);
template<typename ST, typename VT, typename VT2>
void MinusEqual(   const ST& , VT*, const VT2*);

template<typename ST, typename VT>
void MultiplyEqual(const ST& , VT*, const VT*);
template<typename ST, typename VT>
void MultiplyEqual(const ST& , VT*, const VT&);
template<typename ST, typename VT, typename VT2>
void MultiplyEqual(const ST& n, VT* src, const VT2*);
template<typename ST, typename VT, typename VT2>
void MultiplyEqual(const ST& n, VT* src, const VT2&);

template<typename ST, typename VT>
void DivideEqual(  const ST& , VT*, const VT*);
template<typename ST, typename VT>
void DivideEqual(  const ST& , VT*, const VT&);



template<typename ST, typename VT>
void Assign(const ST& len, VT* src, const VT& value){
    const auto count = static_cast<ptrdiff_t>(len);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] = value;
    }
}

template<typename ST, typename VT>
void AddEqual(const ST& n, VT* src, const VT* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] += dst[i];
    }
}
template<typename ST, typename VT, typename VT2>
void AddEqual(const ST& n, VT* a, const VT2* b) {
    // std::cout << "Add Equal 2T" << std::endl;
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        a[i] += b[i];
    }
}

template<typename ST, typename VT>
void MinusEqual(const ST& n, VT* src, const VT* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] -= dst[i];
    }
}
template<typename ST, typename VT, typename VT2>
void MinusEqual(const ST& n, VT* src, const VT2* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] -= dst[i];
    }
}
template<typename ST, typename VT>
void MultiplyEqual(const ST& n, VT* src, const VT* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] *= dst[i];
    }
}
template<typename ST, typename VT>
void DivideEqual(const ST& n, VT* src, const VT* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] /= dst[i];
    }
}
template<typename ST, typename VT>
void AddEqual(const ST& n, VT* src, const VT& dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] += dst;
    }
}
template<typename ST, typename VT>
void MinusEqual(const ST& n, VT* src, const VT& dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] -= dst;
    }
}
template<typename ST, typename VT>
void MultiplyEqual(const ST& n, VT* src, const VT& dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] *= dst;
    }
}
template<typename ST, typename VT, typename VT2>
void MultiplyEqual(const ST& n, VT* src, const VT2* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] *= dst[i];
    }
}
template<typename ST, typename VT, typename VT2>
void MultiplyEqual(const ST& n, VT* src, const VT2& dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] *= dst;
    }
}
template<typename ST, typename VT>
void DivideEqual(const ST& n, VT* src, const VT& dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] /= dst;
    }
}
template<typename ST, typename VT, typename VT2>
void DivideEqual(const ST& n, VT* src, const VT2* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] /= dst[i];
    }
}
template<typename ST, typename VT>
void Nagative(const ST& n, VT* src) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        src[i] =  -(src[i]);
    }
}
template<typename ST, typename VT>
void Nagative(const ST& n, const VT* src,  VT* dst) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        dst[i] =  -(src[i]);
    }
}

template<typename ST, typename VT>
void Multiply(const ST& n, const VT* a, const VT* b, VT* res) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        res[i] = a[i] * b[i];
    }
}

template<typename ST, typename VT>
void Multiply(const ST& n, const VT* a, VT factor, VT* res) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        res[i] = a[i] * factor;
    }
}

template<typename ST, typename VT>
void Add(const ST& n, const VT* a, const VT* b, VT* res) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        res[i] = a[i] + b[i];
    }
}
template<typename ST, typename VT>
void AddInterval(const ST& start, const ST& end, const VT* a, const VT* b, VT* res) {
    for (ST i = start; i < end; ++i) {
        res[i] = a[i] + b[i];
    }
}
#ifdef __ARM_NEON_H
template<typename ST>
void AddUnrollNeon(const ST& n, const float32_t* a, const float32_t* b, float32_t* res){
    ST i = 0;
    ST ns = n - 3;
    for (; i < ns; i += 4) {
        auto vr = vaddq_f32(vld1q_f32(&a[i]), vld1q_f32(&b[i]));
        vst1q_f32(&res[i], vr);
    }
    for (; i < n; ++i) {
        res[i] = a[i] + b[i];
    }
}
template<typename ST>
void AddUnrollNeon(const ST& n, const float64_t* a, const float64_t* b, float64_t* res){
    ST i = 0;
    ST ns = n - 1;
    for (; i < ns; i += 2) {
        auto vr = vaddq_f64(vld1q_f64(&a[i]), vld1q_f64(&b[i]));
        vst1q_f64(&res[i], vr);
    }
    for (; i < n; ++i) {
        res[i] = a[i] + b[i];
    }
}
#endif

template<int N, class VT>
struct AddLoop {
    static void run(const VT* a, const VT* b, VT* res) {
        AddLoop<N - 1, VT>::run(a, b, res); 
        res[N] = a[N] + b[N];
    }

    static void (*funcRunPtr)(const VT* a, const VT* b, VT* res);
};

template<class VT>
struct AddLoop<0, VT> {
    static void run(const VT* a, const VT* b, VT* res) {
        res[0] = a[0] + b[0];
    }
    static void (*funcRunPtr)(const VT* a, const VT* b, VT* res);
};

template <int SIZEN, typename VT>
void AddUnroll(const VT* a, const VT* b, VT* res) {
    AddLoop<SIZEN, VT>::run(a, b, res);
}

template <typename VT, int... Ns>
void AddUnrollBatch(const VT* a, const VT* b, VT* res, int size, std::integer_sequence<int, Ns...>) {
    int dummy[] = { (size == Ns ? (AddUnroll<Ns>(a, b, res), 0) : 0)... };
    (void)dummy;  
}

template <typename VT>
void AddUnroll256(const int& n, const VT* a, const VT* b, VT* res) {
    AddUnrollBatch(a, b, res, n, std::make_integer_sequence<int, 256>());
}


template<typename ST, typename VT>
void AddUnroll(const ST& n, const VT* a, const VT* b, VT* res) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; i += 4) {
        if (count - i >= 4) {
#ifdef __ARM_NEON_ON
            AddUnrollNeon(4, a + i, b + i, res + i);
#else
            res[i]     = a[i]     + b[i];
            res[i + 1] = a[i + 1] + b[i + 1];
            res[i + 2] = a[i + 2] + b[i + 2];
            res[i + 3] = a[i + 3] + b[i + 3];
#endif
        } else {
            AddInterval(i, count, a, b, res);
        }
    }
}
template<typename ST, typename VT>
void Minus(const ST& n, const VT* a, const VT* b, VT* res) {
    const auto count = static_cast<ptrdiff_t>(n);
#pragma omp for schedule(static)
    for (ptrdiff_t i = 0; i < count; ++i) {
        res[i] = a[i] - b[i];
    }
}


}

#endif

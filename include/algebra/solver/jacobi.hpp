#ifndef _SOLVER_JACOBI_HPP_
#define _SOLVER_JACOBI_HPP_

#include "algebra/algebra_define.hpp"
#include "algebra/array/array_list.hpp"
#include "algebra/matrix/matrix_scr.hpp"
#include "algebra/blas/blas_1.hpp"
#include "solver_define.hpp"

#include <list>
#include <utility>

namespace carpio{

template<class VALUE>
class Jacobi_: public Solver_<VALUE> {
public:
    typedef VALUE Vt;
    typedef typename ArrayListV_<Vt>::size_type St;
    typedef MatrixSCR_<VALUE> MatSCR;
    typedef MatrixV_<VALUE>   Mat;
    typedef ArrayListV_<VALUE> Arr;
    typedef std::list<double> Listr;

    Jacobi_(int max_iter = 100, Vt tol = 1e-6) :
            Solver_<VALUE>(max_iter, tol) {
    }

    int solve(const MatSCR &A, // A  The matrix
                    Arr &x,    // x
              const Arr& b     // b
            ) {
        this->_init();
        return this->_solve(A, x, b);
    }

    int solve(
                const Mat& A,    // dense matrix
                      Arr &x,    // x
                const Arr& b
                ){
        this->_init();
        return this->_solve(A, x, b);
    }

protected:
    // Each row requires a nonzero diagonal entry.
    void _build_iteration_matrix(MatSCR& T, Arr& C, const Arr& b) {
        const auto rows = static_cast<ptrdiff_t>(T.size_i());
        #pragma omp for schedule(static)
        for (ptrdiff_t i = 0; i < rows; ++i) {
            const St row   = static_cast<St>(i);
            const St begin = T.row_ptr(row);
            const St end   = T.row_ptr(row + 1);
            Vt diagonal{};
            for (St j = begin; j < end; ++j) {
                if (T.col_ind(j) == row) {
                    diagonal = T.val(j);
                    T.val(j) = Vt{};
                    break;
                }
            }
            ASSERT(diagonal != Vt{});
            C[row] = b[row] / diagonal;
            for (St j = begin; j < end; ++j) {
                T.val(j) = -T.val(j) / diagonal;
            }
        }
    }

    int _solve(const MatSCR& A, Arr& x, const Arr& b) {
        const St n = b.size();
        MatSCR T(A);
        Arr C(n);
        Arr buffer(n);
        Arr r(n);
        Arr* current = &x;
        Arr* next = &buffer;

        Vt normb{};
        Vt resid{};
        int iterations = 0;
        bool converged = false;

        #pragma omp parallel
        {
            MultiplyAdd(-1, A, *current, 1, b, r);
            Nrm2(b, normb);
            Nrm2(r, resid);
            #pragma omp single
            {
                if (normb == Vt{}) {
                    normb = Vt{1};
                }
                resid /= normb;
                converged = resid <= this->_tol;
            }

            if (!converged) {
                _build_iteration_matrix(T, C, b);
                for (int i = 1; i <= this->_max_iter; ++i) {
                    MultiplyAdd(1, T, *current, 1, C, *next);
                    MultiplyAdd(-1, A, *next, 1, b, r);
                    Nrm2(r, resid);

                    #pragma omp single
                    {
                        resid /= normb;
                        this->_lresid.push_back(resid);
                        iterations = i;
                        std::swap(current, next);
                        converged = resid <= this->_tol;
                    }
                    if (converged) {
                        break;
                    }
                }
            }
        }

        // Odd iteration counts leave the latest solution in the buffer.
        if (current != &x) {
            x = *current;
        }
        this->_residual = resid;
        this->_num_iter = iterations;
        return converged ? 0 : 1;
    }


    /*
    * Runs the Jacobi method for A*x = b.
    *
    * ON ENTRY :
    * A an n-by-n matrix A[i][i] is not 0;
    * x start vector for the iteration and the return vector
    * b an n-dimensional vector;
    *
    * ON RETURN :
    * The status of the solver */
    int _solve(
            const Mat &A,     // A  The matrix
                  Arr &x,     // x
            const Arr& b     )// b
            {
        Vt resid;

        Vt normb = Nrm2(b);
        Arr r = b - A * x;
        //
        if (normb == 0.0)
            normb = 1;

        if ((resid = Nrm2(r) / normb) <= this->_tol) {
            this->_residual = resid;
            this->_num_iter = 0;
            return 0;
        }

        Arr newx(x.size());
        Arr dx(x.size());
        St  n = x.size();
        for (int iter = 1; iter <= this->_max_iter; ++iter) {
            Vt sum = 0.0;
            for (St i = 0; i < n; i++) {
                dx[i] = b[i];
                for (St j = 0; j < n; j++){
                    dx[i] -= A[i][j] * x[j];
                }
                dx[i]   /= A[i][i] + _SMALL_;
                newx[i] += dx[i];
            }
            // critic
            r = b - A * newx;
            resid = Nrm2(r) / normb;
            this->_lresid.push_back(resid);
            if (resid <= this->_tol) {
                this->_residual = resid;
                this->_num_iter = iter;
                return 0;
            }
            // copy
            x = newx;
        }
        return 1;
    }
};


}

#endif

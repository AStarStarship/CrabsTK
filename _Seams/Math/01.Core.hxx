// Copyright AStarship <https://astarship.net>.
#pragma once
#include "../_Config.h"
#if _Seam != _CrabsTKMathRelease
#include <ASCIICrabs/_Debug.h>
#else
#include <ASCIICrabs/_Release.h>
#endif
#include <ASCIICrabs/Test.h>
namespace CTKMathTest {
using namespace ::_;
using namespace ::CTK;
using namespace ::CTK::Math;

inline const CHA* Core(const CHA* args) {
#if _Seam >= _CrabsTKMathCore
  _ATestBegin;
  (void)args;

  // Host FP64 row-major BLAS: GEMM over every transpose combination, then
  // GEMV, the beta/scale contracts and the helper kernels. All fixtures are
  // exactly representable so the 1e-12 tolerance (the README's finite-
  // numerical tolerance) is not loosened.

  {
    const FPD a[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};    // 2x3, lda=3
    const FPD b[] = {7.0, 8.0, 9.0, 10.0, 11.0, 12.0}; // 3x2, ldb=2
    FPD c[4];
    GemmRR(1.0, a, 3, 2, 3, b, 2, 2, 0.0, c, 2);
    _DCheckClose(c[0], 58.0, 1e-12, "GemmRR 2x3*3x2 c[0]");
    _DCheckClose(c[1], 64.0, 1e-12, "GemmRR 2x3*3x2 c[1]");
    _DCheckClose(c[2], 139.0, 1e-12, "GemmRR 2x3*3x2 c[2]");
    _DCheckClose(c[3], 154.0, 1e-12, "GemmRR 2x3*3x2 c[3]");
  }

  {
    // 2x2 fixtures for the transpose combinations.
    const FPD a[] = {1.0, 2.0, 3.0, 4.0};  // stored 2x2
    const FPD b[] = {5.0, 6.0, 7.0, 8.0};  // stored 2x2
    FPD c[4];
    // C = A^T * B, A stored row-major as (k x m).
    GemmTNR(1.0, a, 2, 2, 2, b, 2, 2, 0.0, c, 2);
    _DCheckClose(c[0], 26.0, 1e-12, "GemmTNR c[0]");
    _DCheckClose(c[3], 44.0, 1e-12, "GemmTNR c[3]");
    // C = A * B^T, B stored row-major as (n x k).
    GemmRNT(1.0, a, 2, 2, 2, b, 2, 2, 0.0, c, 2);
    _DCheckClose(c[0], 17.0, 1e-12, "GemmRNT c[0]");
    _DCheckClose(c[3], 53.0, 1e-12, "GemmRNT c[3]");
    // C = A^T * B^T.
    GemmTTT(1.0, a, 2, 2, 2, b, 2, 2, 0.0, c, 2);
    _DCheckClose(c[0], 23.0, 1e-12, "GemmTTT c[0]");
    _DCheckClose(c[3], 46.0, 1e-12, "GemmTTT c[3]");
  }

  {
    const FPD a[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};  // 2x3, lda=3
    const FPD x[] = {1.0, 1.0, 1.0};
    FPD y[2] = {0.0, 0.0};
    GemvR(1.0, a, 3, 2, 3, x, 0.0, y);
    _DCheckClose(y[0], 6.0, 1e-12, "GemvR y[0]");
    _DCheckClose(y[1], 15.0, 1e-12, "GemvR y[1]");
  }

  {
    // beta=0 must not read stale output: the pre-seeded 999 survives only if
    // the old C is read, so the exact product proves it was replaced.
    const FPD a[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    const FPD b[] = {7.0, 8.0, 9.0, 10.0, 11.0, 12.0};
    FPD c[4] = {999.0, 999.0, 999.0, 999.0};
    GemmRR(1.0, a, 3, 2, 3, b, 2, 2, 0.0, c, 2);
    _DCheckClose(c[0], 58.0, 1e-12, "GemmRR beta=0 ignores stale output");
  }

  {
    FPD c[4] = {1.0, 2.0, 3.0, 4.0};
    Scale(c, 2, 2, 2, 0.0);
    _DCheck(c[0] == 0.0 && c[1] == 0.0 && c[2] == 0.0 && c[3] == 0.0,
            "Scale beta=0 zeroes the matrix");
  }

  {
    FPD old = 3.0;
    _DCheckClose(Accumulate(5.0, 0.0, &old), 5.0, 1e-12,
                 "Accumulate beta=0 returns the value");
    _DCheckClose(Accumulate(5.0, 2.0, &old), 11.0, 1e-12,
                 "Accumulate beta scales old output");
  }

  {
    FPD m[4] = {1.0, 2.0, 3.0, 4.0};
    ZeroMatrix(m, 4);
    _DCheck(m[0] == 0.0 && m[1] == 0.0 && m[2] == 0.0 && m[3] == 0.0,
            "ZeroMatrix writes zero");
  }

  {
    const FPD a[] = {1.0, 2.0, 3.0};
    const FPD same[] = {1.0, 2.0, 3.0};
    const FPD diff[] = {1.5, 2.0, 2.5};
    _DCheckClose(MaxErr(a, same, 3), 0.0, 1e-12, "MaxErr identical is zero");
    _DCheckClose(MaxErr(a, diff, 3), 0.5, 1e-12, "MaxErr reports max error");
  }

  {
    FPD3 v = FPD3(3.0, 0.0, 4.0);
    FPD norm = Stem::Normalize3(&v);
    _DCheckClose(norm, 5.0, 1e-12, "Normalize3 returns the original norm");
    _DCheckClose(v.x, 0.6, 1e-12, "Normalize3 x component");
    _DCheckClose(v.z, 0.8, 1e-12, "Normalize3 z component");
  }

  {
    FPD3 e = Stem::EulerTo3D(0.0, 0.0, 0.0);
    _DCheckClose(e.x, 0.0, 1e-12, "EulerTo3D x at the origin");
    _DCheckClose(e.z, 1.0, 1e-12, "EulerTo3D z at the origin");
  }

  {
    FPD depth = 0.0;
    FPD2 q = Stem::IsoProject(FPD3(1.0, 1.0, 0.0), &depth);
    _DCheckClose(depth, 1.0, 1e-12, "IsoProject depth");
    _DCheckClose(q.y, 1.4142, 1e-12, "IsoProject sy");
  }

#endif
  return _NilP;
}
}  //< namespace CTKMathTest

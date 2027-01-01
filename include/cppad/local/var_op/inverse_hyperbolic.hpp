// SPDX-License-Identifier: EPL-2.0 OR GPL-2.0-or-later
#ifndef CPPAD_LOCAL_VAR_OP_INVERSE_HYPERBOLIC_HPP
#define CPPAD_LOCAL_VAR_OP_INVERSE_HYPERBOLIC_HPP

namespace CppAD {
namespace local {
namespace var_op {

template <class Base> inline Base asinh_denominator(const Base &x) {
  const Base one(1.0), magnitude = fabs(x);
  const Base scale = CondExpGt(magnitude, one, magnitude, one);
  const Base u = CondExpGt(magnitude, one, one, x), v = one / scale;
  return scale * sqrt(u * u + v * v);
}

template <class Base> inline Base acosh_denominator(const Base &x) {
  return sqrt(x - Base(1.0)) * sqrt(x + Base(1.0));
}

// Both operators satisfy b b' = x x' and b z' = x'. Divide by b[0]
// before forming products, including for large Taylor directions.
template <class Base>
inline void inverse_hyperbolic_forward(size_t j, size_t stride,
                                       size_t direction, const Base *x, Base *b,
                                       Base *z) {
  const size_t m = 1 + (j - 1) * stride + direction;
  b[m] = (x[0] / b[0]) * x[m];
  z[m] = x[m] / b[0];
  for (size_t k = 1; k < j; ++k) {
    const size_t i = 1 + (k - 1) * stride + direction;
    const size_t l = m - k * stride;
    const Base weight = Base(double(k)) / Base(double(j));
    const Base ratio = b[l] / b[0];
    b[m] += weight * ((x[l] / b[0]) * x[i] - ratio * b[i]);
    z[m] -= weight * z[i] * ratio;
  }
}

} // namespace var_op
} // namespace local
} // namespace CppAD
#endif

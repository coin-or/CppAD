// SPDX-License-Identifier: EPL-2.0 OR GPL-2.0-or-later
#ifndef TEST_MORE_GENERAL_TEST_INVERSE_HYPERBOLIC_HPP
#define TEST_MORE_GENERAL_TEST_INVERSE_HYPERBOLIC_HPP

#include <cppad/cppad.hpp>
#include <iostream>
#include <vector>

inline bool test_inverse_hyperbolic(bool cosine) {
  using CppAD::AD;
  using Vec = std::vector<double>;
  bool ok = true;
  auto CHECK = [&](double value, double expected) {
    if (!CppAD::NearEqual(value, expected, 1e-12, 0.0)) {
      std::cerr << "expected " << expected << ", got " << value << '\n';
      ok = false;
    }
  };
  std::vector<AD<double>> x(1), y(1);
  x[0] = 1e200;
  CppAD::Independent(x);
  y[0] = cosine ? CppAD::acosh(x[0]) : CppAD::asinh(x[0]);
  CppAD::ADFun<double> f(x, y);
  for (double sign : {1.0, -1.0}) {
    if (cosine && sign < 0)
      continue;
    f.Forward(0, Vec{sign * 1e200});
    CHECK(f.Forward(1, Vec{1.0})[0], 1e-200);
    CHECK(f.Reverse(1, Vec{1.0})[0], 1e-200);
    if (!ok)
      continue;
    CHECK(f.Forward(1, Vec{sign * 1e200, 1e200})[1], 1.0);
    CHECK(f.Forward(2, Vec{0.0})[0], -sign / 2);
    CHECK(f.Reverse(3, Vec{1.0})[2], 1e-200);
    f.Forward(1, 2, Vec{1e200, -1e200});
    Vec second = f.Forward(2, 2, Vec{0.0, 0.0});
    CHECK(second[0], -sign / 2);
    CHECK(second[1], -sign / 2);
  }
  if (cosine) {
    x[0] = 6.0;
    CppAD::Independent(x);
    y[0] = CppAD::acosh(CppAD::pow(x[0], AD<double>(200.0)));
    CppAD::ADFun<double> g(x, y);
    CHECK(g.Forward(1, Vec{1.0})[0], 200.0 / 6);
    CHECK(g.Reverse(1, Vec{1.0})[0], 200.0 / 6);
    if (ok)
      CHECK(g.Reverse(2, Vec{1.0})[1], -200.0 / 36);
  }
  return ok;
}
#endif

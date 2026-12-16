// This file is part of EigenQP.
//
// EigenQP is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// EigenQP is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with EigenQP.  If not, see <http://www.gnu.org/licenses/>.

// includes
// std
#include <iostream>
#include <vector>

// boost
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MODULE Eigen_QuadProg
#include <boost/math/constants/constants.hpp>
#include <boost/test/floating_point_comparison.hpp>
#include <boost/test/unit_test.hpp>

// Eigen
#include <Eigen/Dense>

// eigen-quadprog
#include <eigen-quadprog/QuadProg.h>

struct QP1
{
  QP1()
  {
    nrvar = 6;
    nreq = 3;
    nrineq = 2;

    Q.resize(nrvar, nrvar);
    Aeq.resize(nreq, nrvar);
    Aineq.resize(nrineq, nrvar);

    C.resize(nrvar);
    Beq.resize(nreq);
    Bineq.resize(nrineq);
    XL.resize(nrvar);
    XU.resize(nrvar);
    X.resize(nrvar);

    Aeq << 1., -1., 1., 0., 3., 1., -1., 0., -3., -4., 5., 6., 2., 5., 3., 0., 1., 0.;
    Beq << 1., 2., 3.;

    Aineq << 0., 1., 0., 1., 2., -1., -1., 0., 2., 1., 1., 0.;
    Bineq << -1., 2.5;

    // with  x between ci and cs:
    XL << -1000., -10000., 0., -1000., -1000., -1000.;
    XU << 10000., 100., 1.5, 100., 100., 1000.;

    // and minimize 0.5*x'*Q*x + p'*x with
    C << 1., 2., 3., 4., 5., 6.;
    Q.setIdentity();

    X << 1.7975426, -0.3381487, 0.1633880, -4.9884023, 0.6054943, -3.1155623;
  }

  int nrvar, nreq, nrineq;
  Eigen::MatrixXd Q, Aeq, Aineq;
  Eigen::VectorXd C, Beq, Bineq, XL, XU, X;
};

void ineqWithXBounds(Eigen::MatrixXd & Aineq,
                     Eigen::VectorXd & Bineq,
                     const Eigen::VectorXd & XL,
                     const Eigen::VectorXd & XU)
{
  double inf = std::numeric_limits<double>::infinity();

  std::vector<std::pair<int, double>> lbounds, ubounds;

  for(int i = 0; i < XL.rows(); ++i)
  {
    if(XL[i] != -inf) lbounds.emplace_back(i, XL[i]);
    if(XU[i] != inf) ubounds.emplace_back(i, XU[i]);
  }

  long int nrconstr = Bineq.rows() + static_cast<long int>(lbounds.size()) + static_cast<long int>(ubounds.size());

  Eigen::MatrixXd A(Eigen::MatrixXd::Zero(nrconstr, Aineq.cols()));
  Eigen::VectorXd B(Eigen::VectorXd::Zero(nrconstr));

  A.block(0, 0, Aineq.rows(), Aineq.cols()) = Aineq;
  B.segment(0, Bineq.rows()) = Bineq;

  int start = static_cast<int>(Aineq.rows());

  for(int i = 0; i < static_cast<int>(lbounds.size()); ++i)
  {
    const auto & b = lbounds[i];
    A(start, b.first) = -1.;
    B(start) = -b.second;
    ++start;
  }

  for(int i = 0; i < static_cast<int>(ubounds.size()); ++i)
  {
    const auto & b = ubounds[i];
    A(start, b.first) = 1.;
    B(start) = b.second;
    ++start;
  }

  Aineq = A;
  Bineq = B;
}

BOOST_AUTO_TEST_CASE(QuadProgDense)
{
  QP1 qp1;
  ineqWithXBounds(qp1.Aineq, qp1.Bineq, qp1.XL, qp1.XU);

  int nrineq = static_cast<int>(qp1.Aineq.rows());
  Eigen::QuadProgDense qp(qp1.nrvar, qp1.nreq, nrineq);

  qp.solve(qp1.Q, qp1.C, qp1.Aeq, qp1.Beq, qp1.Aineq, qp1.Bineq);

  BOOST_CHECK_SMALL((qp.result() - qp1.X).norm(), 1e-6);

  // give the decomposition to quad prog
  // ok that's not realy clever with QP1 because Q is identity.
#if EIGEN_VERSION_AT_LEAST(3, 2, 90)
  Eigen::MatrixXd Linv = qp1.Q.llt().matrixU();
  qp.solve(Linv.inverse(), qp1.C,
#else
  Eigen::MatrixXd U = qp1.Q.llt().matrixU();
  Eigen::MatrixXd Linv = U.inverse();
  qp.solve(Linv, qp1.C,
#endif
           qp1.Aeq, qp1.Beq, qp1.Aineq, qp1.Bineq, true);

  BOOST_CHECK_SMALL((qp.result() - qp1.X).norm(), 1e-6);
}

BOOST_AUTO_TEST_CASE(QuadProgSparse)
{
  QP1 qp1;
  ineqWithXBounds(qp1.Aineq, qp1.Bineq, qp1.XL, qp1.XU);

  int nrineq = static_cast<int>(qp1.Aineq.rows());
  Eigen::QuadProgSparse qp(qp1.nrvar, qp1.nreq, nrineq);

  Eigen::SparseMatrix<double> SAeq(qp1.Aeq.sparseView());
  Eigen::SparseMatrix<double> SAineq(qp1.Aineq.sparseView());
  SAeq.makeCompressed();
  SAineq.makeCompressed();

  qp.solve(qp1.Q, qp1.C, SAeq, qp1.Beq, SAineq, qp1.Bineq);

  BOOST_CHECK_SMALL((qp.result() - qp1.X).norm(), 1e-6);

  // give the decomposition to quad prog
  // ok that's not realy clever with QP1 because Q is identity.
#if EIGEN_VERSION_AT_LEAST(3, 2, 90)
  Eigen::MatrixXd Linv = qp1.Q.llt().matrixU();
  qp.solve(Linv.inverse(), qp1.C,
#else
  Eigen::MatrixXd U = qp1.Q.llt().matrixU();
  Eigen::MatrixXd Linv = U.inverse();
  qp.solve(Linv, qp1.C,
#endif
           SAeq, qp1.Beq, SAineq, qp1.Bineq, true);

  BOOST_CHECK_SMALL((qp.result() - qp1.X).norm(), 1e-6);
}

// Problems with variables weighted 1e7 next to unit weights, as the slack variables of a walking controller's QPs.
// Their step directions are ~1e-7, which an absolute test on |z|^2 reads as zero: the solver reported feasible
// problems infeasible or stopped above the optimum. The first three failed with the 1000 + |z|^2 == 1000 test, the
// last two with quadprog's |z|^2 <= vsmall as well. The reference optima are PIQP's at eps 1e-14.
struct WeightedQP
{
  Eigen::MatrixXd Q, Aineq;
  Eigen::VectorXd C, Bineq, X;
  double obj;
};

std::vector<WeightedQP> weightedQPs()
{
  std::vector<WeightedQP> qps(5);
  // One bound on a heavily weighted variable: was reported infeasible.
  qps[0].Q = Eigen::MatrixXd::Constant(1, 1, 1e7);
  qps[0].C = Eigen::VectorXd::Zero(1);
  qps[0].Aineq = Eigen::MatrixXd::Constant(1, 1, -1.);
  qps[0].Bineq = Eigen::VectorXd::Constant(1, -1.);
  qps[0].X = Eigen::VectorXd::Constant(1, 1.);
  qps[0].obj = 5e6;
  // Stopped above the optimum (58.49906008 instead of 58.49899040).
  qps[1].Q = Eigen::Vector2d(1e7, 1.).asDiagonal();
  qps[1].C = Eigen::Vector2d(0.9, -2.);
  qps[1].Aineq.resize(5, 2);
  qps[1].Aineq << -1.3, 0.1, -0.3, 0., -0.9, 0.9, 0.8, 0.1, 1.1, 0.5;
  qps[1].Bineq.resize(5);
  qps[1].Bineq << -0.9, 0.4, -1., 0.9, 0.;
  qps[1].X = Eigen::Vector2d(1.42097599e-05, -8.99981527);
  qps[1].obj = 58.4989903965625;
  // At the optimum, the last constraint is violated by rounding only (-4e-16): adding it found it dependent on the
  // two active ones and reported the problem infeasible.
  qps[2].Q = Eigen::Vector2d(1., 1e7).asDiagonal();
  qps[2].C = Eigen::Vector2d(-1.4, 3.);
  qps[2].Aineq.resize(4, 2);
  qps[2].Aineq << -0.9, 0.9, 0.1, -0.3, -0.2, 0.4, 0., 0.2;
  qps[2].Bineq.resize(4);
  qps[2].Bineq << 1.3, -0.2, -0.7, 1.1;
  qps[2].X = Eigen::Vector2d(14.5, 5.5);
  qps[2].obj = 151250101.325;
  // Two variables weighted 1e7: was reported infeasible with vsmall.
  qps[3].Q = Eigen::Vector2d(1e7, 1e7).asDiagonal();
  qps[3].C = Eigen::Vector2d(0.2, 0.9);
  qps[3].Aineq.resize(4, 2);
  qps[3].Aineq << 0.6, -0.6, 0.5, -0.3, -0.3, 0.1, -1.5, 1.2;
  qps[3].Bineq.resize(4);
  qps[3].Bineq << -0.7, 1., 0.1, 1.5;
  qps[3].X = Eigen::Vector2d(1. / 12., 1.25);
  qps[3].obj = 7847223.36388889;
  // Stopped 22 % above the optimum with vsmall (450951.1 instead of 369822.3).
  qps[4].Q = Eigen::Vector2d(1e7, 1e7).asDiagonal();
  qps[4].C = Eigen::Vector2d(1.3, -0.6);
  qps[4].Aineq.resize(4, 2);
  qps[4].Aineq << -0.2, -0.7, -0.2, -0.4, -1.1, 0.2, 0.6, -1.4;
  qps[4].Bineq.resize(4);
  qps[4].Bineq << 0.8, -0.1, 0.2, -0.4;
  qps[4].X = Eigen::Vector2d(-1. / 26., 7. / 26.);
  qps[4].obj = 369822.273668639;
  return qps;
}

template<typename Solve>
void checkWeighted(Solve solve)
{
  for(const auto & p : weightedQPs())
  {
    Eigen::VectorXd x;
    BOOST_REQUIRE(solve(p, x));
    double obj = 0.5 * x.dot(p.Q * x) + p.C.dot(x);
    BOOST_CHECK_SMALL((obj - p.obj) / p.obj, 1e-10);
    BOOST_CHECK_SMALL((x - p.X).norm(), 1e-6);
    BOOST_CHECK((p.Aineq * x - p.Bineq).maxCoeff() < 1e-9);
  }
}

BOOST_AUTO_TEST_CASE(QuadProgDenseWeighted)
{
  checkWeighted(
      [](const WeightedQP & p, Eigen::VectorXd & x)
      {
        int n = static_cast<int>(p.C.rows()), m = static_cast<int>(p.Bineq.rows());
        Eigen::QuadProgDense qp(n, 0, m);
        bool ok = qp.solve(p.Q, p.C, Eigen::MatrixXd(0, n), Eigen::VectorXd(0), p.Aineq, p.Bineq);
        x = qp.result();
        return ok;
      });
}

BOOST_AUTO_TEST_CASE(QuadProgSparseWeighted)
{
  checkWeighted(
      [](const WeightedQP & p, Eigen::VectorXd & x)
      {
        int n = static_cast<int>(p.C.rows()), m = static_cast<int>(p.Bineq.rows());
        Eigen::QuadProgSparse qp(n, 0, m);
        Eigen::SparseMatrix<double> Aeq(0, n), Aineq(p.Aineq.sparseView());
        Aineq.makeCompressed();
        bool ok = qp.solve(p.Q, p.C, Aeq, Eigen::VectorXd(0), Aineq, p.Bineq);
        x = qp.result();
        return ok;
      });
}

#include <quiz.h>
#include "../graph/sequence_analysis.h"
#include <cmath>

using namespace Sequence;

typedef double (*Term)(int n);

static SequenceAnalysis analysis(Term term, int firstRank = 0) {
  double terms[SequenceAnalysis::k_maxNumberOfTerms];
  for (int i = 0; i < SequenceAnalysis::k_maxNumberOfTerms; i++) {
    terms[i] = term(firstRank + i);
  }
  return SequenceAnalysis(terms, SequenceAnalysis::k_maxNumberOfTerms, firstRank);
}

static void assert_kind(Term term, SequenceAnalysis::Kind kind, double parameter, SequenceAnalysis::Variation variation) {
  SequenceAnalysis a = analysis(term);
  quiz_assert(a.kind() == kind);
  quiz_assert(std::isnan(parameter) ? std::isnan(a.parameter()) : std::fabs(a.parameter() - parameter) < 1e-12);
  quiz_assert(a.variation() == variation);
}

static void assert_limit(Term term, double limit, double precision = 1e-7) {
  SequenceAnalysis a = analysis(term);
  quiz_assert(a.limitType() == SequenceAnalysis::Limit::Finite);
  quiz_assert(std::fabs(a.limit() - limit) <= precision);
}

static void assert_no_finite_limit(Term term, SequenceAnalysis::Limit limit) {
  quiz_assert(analysis(term).limitType() == limit);
}

QUIZ_CASE(sequence_analysis_kind) {
  typedef SequenceAnalysis::Kind Kind;
  typedef SequenceAnalysis::Variation Variation;
  assert_kind([](int n) { return 3.0; }, Kind::Constant, NAN, Variation::Constant);
  assert_kind([](int n) { return 3.0 * n - 2.0; }, Kind::Arithmetic, 3.0, Variation::Increasing);
  assert_kind([](int n) { return 1.0 - 0.1 * n; }, Kind::Arithmetic, -0.1, Variation::Decreasing);
  assert_kind([](int n) { return 2.0 * std::pow(0.5, n); }, Kind::Geometric, 0.5, Variation::Decreasing);
  assert_kind([](int n) { return std::pow(-2.0, n); }, Kind::Geometric, -2.0, Variation::NotMonotonic);
  assert_kind([](int n) { return static_cast<double>(n) * n; }, Kind::Other, NAN, Variation::Increasing);
}

QUIZ_CASE(sequence_analysis_limit) {
  assert_limit([](int n) { return 1.0 / n; }, 0.0);
  assert_limit([](int n) { return (n + 1.0) / (n + 2.0); }, 1.0);
  assert_limit([](int n) { return std::pow(1.0 + 1.0 / n, n); }, M_E);
  assert_limit([](int n) { return std::pow(-1.0, n) / n; }, 0.0);
  assert_limit([](int n) { return 1.0 / std::sqrt(n); }, 0.0);
  assert_limit([](int n) { return 3.0 + std::pow(0.9999, n); }, 3.0);
  assert_limit([](int n) { return std::cos(n) / n; }, 0.0, 0.0);
  assert_limit([](int n) {
    double x = 1.0;
    for (int i = 0; i < n; i++) {
      x = (x + 2.0 / x) / 2.0;
    }
    return x;
  }, std::sqrt(2.0), 1e-14);
}

QUIZ_CASE(sequence_analysis_no_finite_limit) {
  typedef SequenceAnalysis::Limit Limit;
  assert_no_finite_limit([](int n) { return std::log(n); }, Limit::PlusInfinity);
  assert_no_finite_limit([](int n) { return -std::sqrt(n); }, Limit::MinusInfinity);
  assert_no_finite_limit([](int n) { return std::pow(5.0, n); }, Limit::PlusInfinity);
  assert_no_finite_limit([](int n) { return n + 2.0 * std::sin(n); }, Limit::PlusInfinity);
  assert_no_finite_limit([](int n) { return std::pow(-1.0, n); }, Limit::None);
  assert_no_finite_limit([](int n) { return std::pow(-2.0, n); }, Limit::None);
  assert_no_finite_limit([](int n) { return std::sin(n); }, Limit::None);
  // It's not possible to know with these terms
  assert_no_finite_limit([](int n) { return 5.0 + 100.0 / (n + 300.0); }, Limit::Unknown);
  assert_no_finite_limit([](int n) { return std::log(5.0 - n); }, Limit::Unknown);
}

#include <quiz.h>
#include <cmath>
#include "../space/space_store.h"

namespace Regression {

static bool isClose(double a, double b) {
  return std::fabs(a - b) <= 1e-9 * std::fmax(1.0, std::fabs(b));
}

static void fill(SpaceStore * store, const double (*points)[3], int numberOfPoints) {
  store->reset();
  for (int j = 0; j < numberOfPoints; j++) {
    for (int i = 0; i < 3; i++) {
      store->set(points[j][i], i, j);
    }
  }
}

static void assert_fit_is(SpaceStore * store, SpaceStore::Model model, const double * coefficients, double r2) {
  store->setModel(model);
  quiz_assert(store->fit());
  for (int k = 0; k < store->numberOfCoefficients(); k++) {
    quiz_assert(isClose(store->coefficient(k), coefficients[k]));
  }
  quiz_assert(isClose(store->determinationCoefficient(), r2));
}

QUIZ_CASE(regression_space_data) {
  SpaceStore store;
  store.set(1.0, 0, 0);
  store.set(2.0, 1, 1);
  store.set(3.0, 2, 2);
  quiz_assert(store.numberOfPoints() == 3);
  quiz_assert(store.get(0, 0) == 1.0 && store.get(1, 0) == 0.0 && store.get(1, 1) == 2.0);
  store.deletePointAtIndex(0);
  quiz_assert(store.numberOfPoints() == 2 && store.get(1, 0) == 2.0 && store.get(2, 1) == 3.0);
  store.resetColumn(1);
  quiz_assert(store.numberOfPoints() == 2 && store.get(1, 0) == 0.0);
  for (int j = 0; j < SpaceStore::k_maxNumberOfPoints + 5; j++) {
    store.set(1.0, 0, store.numberOfPoints());
  }
  quiz_assert(store.numberOfPoints() == SpaceStore::k_maxNumberOfPoints);
}

QUIZ_CASE(regression_space_plane) {
  SpaceStore store;
  // On z=2x-3y+1
  constexpr double exact[][3] = {{0, 0, 1}, {1, 0, 3}, {0, 1, -2}, {2, 5, -10}, {-3, 4, -17}};
  fill(&store, exact, 5);
  constexpr double exactCoefficients[] = {2, -3, 1};
  assert_fit_is(&store, SpaceStore::Model::Plane, exactCoefficients, 1.0);
  quiz_assert(isClose(store.evaluate(10, 10), -9));
  /* z=xy on a square: by symmetry, the plane is z=x/2+y/2-1/4. The residuals are
   * 1/4, the sum of their squares is 1/4 while the total one is 3/4. */
  constexpr double noisy[][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 1}};
  fill(&store, noisy, 4);
  constexpr double noisyCoefficients[] = {0.5, 0.5, -0.25};
  assert_fit_is(&store, SpaceStore::Model::Plane, noisyCoefficients, 2.0 / 3.0);
  // Horizontal
  constexpr double horizontal[][3] = {{0, 0, 7}, {1, 0, 7}, {0, 1, 7}, {1, 1, 7}};
  fill(&store, horizontal, 4);
  constexpr double horizontalCoefficients[] = {0, 0, 7};
  assert_fit_is(&store, SpaceStore::Model::Plane, horizontalCoefficients, 1.0);
}

QUIZ_CASE(regression_space_quadratic) {
  SpaceStore store;
  constexpr double coefficients[] = {1, -2, 0.5, 3, -4, 5};
  int n = 0;
  // Far from the origin, to check the accuracy
  for (int x = 100; x < 104; x++) {
    for (int y = -53; y < -50; y++) {
      store.set(x, 0, n);
      store.set(y, 1, n);
      store.set(x * x - 2 * y * y + 0.5 * x * y + 3 * x - 4 * y + 5, 2, n++);
    }
  }
  store.setModel(SpaceStore::Model::Quadratic);
  quiz_assert(store.fit());
  for (int k = 0; k < 6; k++) {
    quiz_assert(std::fabs(store.coefficient(k) - coefficients[k]) < 1e-6);
  }
  quiz_assert(isClose(store.determinationCoefficient(), 1.0));
}

QUIZ_CASE(regression_space_unsuitable_data) {
  SpaceStore store;
  quiz_assert(!store.fit());
  constexpr double aligned[][3] = {{0, 0, 1}, {1, 1, 3}, {2, 2, -2}, {3, 3, 0}};
  fill(&store, aligned, 4);
  quiz_assert(!store.fit());
  constexpr double sameAbscissa[][3] = {{1, 0, 1}, {1, 1, 3}, {1, 2, -2}};
  fill(&store, sameAbscissa, 3);
  quiz_assert(!store.fit());
  // Many surfaces go through the corners of a square
  constexpr double square[][3] = {{0, 0, 0}, {1, 0, 1}, {0, 1, 2}, {1, 1, 3}, {0, 0, 1}, {1, 1, 2}};
  fill(&store, square, 6);
  store.setModel(SpaceStore::Model::Quadratic);
  quiz_assert(!store.fit());
  store.setModel(SpaceStore::Model::Plane);
  quiz_assert(store.fit());
}

}

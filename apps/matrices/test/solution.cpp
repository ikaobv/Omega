#include <quiz.h>
#include "../solution.h"
#include <apps/shared/global_context.h>
#include <poincare/test/helper.h>
#include <cmath>
#include <initializer_list>
#include <string.h>

using namespace Poincare;
using namespace Shared;

namespace Matrices {

using Operation = MatrixStore::Operation;
using Status = Solution::Status;

static void assert_value_is(const Value & value, const char * text) {
  char buffer[Value::k_textSize];
  value.serialize(buffer, Value::k_textSize);
  quiz_assert_print_if_failure(strcmp(buffer, text) == 0, text);
}

static void solve(Solution * solution, Operation operation, int rows, int columns, std::initializer_list<const char *> values) {
  GlobalContext context;
  MatrixStore store;
  store.setOperation(operation);
  store.setNumberOfRows(rows);
  store.setNumberOfColumns(columns);
  int n = store.numberOfEditableColumns();
  quiz_assert(static_cast<int>(values.size()) == rows * n);
  int k = 0;
  for (const char * text : values) {
    store.setValue(k / n, k % n, Value::Parse(text, &context));
    k++;
  }
  solution->compute(&store);
  // The steps lead to the result
  ValueMatrix last = solution->matrixAfter(solution->numberOfRowOperations());
  for (int i = 0; i < last.numberOfRows(); i++) {
    for (int j = 0; j < last.numberOfColumns(); j++) {
      quiz_assert(last.value(i, j).approximation() == solution->finalMatrix().value(i, j).approximation());
    }
  }
}

static void assert_final_matrix_is(const Solution & solution, int firstColumn, std::initializer_list<const char *> values) {
  const ValueMatrix & matrix = solution.finalMatrix();
  int n = matrix.numberOfColumns() - firstColumn;
  quiz_assert(static_cast<int>(values.size()) == matrix.numberOfRows() * n);
  int k = 0;
  for (const char * text : values) {
    assert_value_is(matrix.value(k / n, firstColumn + k % n), text);
    k++;
  }
}

QUIZ_CASE(matrices_value_parse) {
  GlobalContext context;
  assert_value_is(Value::Parse("3", &context), "3");
  assert_value_is(Value::Parse("-3", &context), "-3");
  assert_value_is(Value::Parse("0.25", &context), "1/4");
  assert_value_is(Value::Parse("-4/6", &context), "-2/3");
  assert_value_is(Value::Parse("√(4)+1/3", &context), "7/3");
  assert_value_is(Value::Parse("√(2)", &context), "1.4142");
  quiz_assert(!Value::Parse("√(2)", &context).isExact());
  quiz_assert(!Value::Parse("10^30", &context).isExact());
  quiz_assert(Value::Parse("1/0", &context).isUndefined());
}

QUIZ_CASE(matrices_value_operations) {
  assert_value_is(Value::Fraction(1, 6) + Value::Fraction(1, 3), "1/2");
  assert_value_is(Value::Fraction(2, 3) * Value::Fraction(-9, 4), "-3/2");
  assert_value_is(Value::Fraction(-2, 3).inverse(), "-3/2");
  // Too large to stay exact
  Value large = Value::Fraction(1, 999999999989) + Value::Fraction(1, 999999999961);
  quiz_assert(!large.isExact());
  quiz_assert(std::fabs(large.approximation() / 2e-12 - 1.0) < 1e-9);
  quiz_assert(!(Value(999999999989) * Value(999999999961)).isExact());
}

QUIZ_CASE(matrices_system) {
  Solution s;
  solve(&s, Operation::System, 3, 3, {
    "2", "1", "-1", "8",
    "-3", "-1", "2", "-11",
    "-2", "1", "2", "-3"
  });
  quiz_assert(s.status() == Status::Success);
  assert_final_matrix_is(s, 3, {"2", "3", "-1"});

  solve(&s, Operation::System, 2, 2, {"1", "1", "1", "2", "2", "3"});
  quiz_assert(s.status() == Status::NoSolution);
  quiz_assert(s.contradictoryRow() == 1);

  solve(&s, Operation::System, 2, 3, {"1", "2", "3", "4", "2", "4", "7", "9"});
  quiz_assert(s.status() == Status::InfinitelyManySolutions);
  quiz_assert(s.pivotRow(0) == 0 && s.pivotRow(1) == -1 && s.pivotRow(2) == 1);
  assert_final_matrix_is(s, 0, {"1", "2", "0", "1", "0", "0", "1", "1"});

  // More equations than unknowns
  solve(&s, Operation::System, 3, 1, {"2", "4", "3", "6", "1", "2"});
  quiz_assert(s.status() == Status::Success);
  solve(&s, Operation::System, 3, 1, {"2", "4", "3", "6", "1", "3"});
  quiz_assert(s.status() == Status::NoSolution);

  // Approximations that cancel out
  solve(&s, Operation::System, 2, 2, {"√(2)", "1", "3", "2", "√(2)", "3√(2)"});
  quiz_assert(s.status() == Status::InfinitelyManySolutions);
}

static void solveTwoMatrices(Solution * solution, Operation operation, int rows, int columns, int secondColumns, std::initializer_list<int> a, std::initializer_list<int> b) {
  MatrixStore store;
  store.setOperation(operation);
  store.setNumberOfRows(rows);
  store.setNumberOfColumns(columns);
  store.setSecondNumberOfColumns(secondColumns);
  for (bool second : {false, true}) {
    store.editSecondMatrix(second);
    int n = store.numberOfEditableColumns();
    std::initializer_list<int> values = second ? b : a;
    quiz_assert(static_cast<int>(values.size()) == store.numberOfEditableRows() * n);
    int k = 0;
    for (int value : values) {
      store.setValue(k / n, k % n, Value(value));
      k++;
    }
  }
  // The result does not depend on the matrix that is being edited
  solution->compute(&store);
}

QUIZ_CASE(matrices_sum) {
  Solution s;
  solveTwoMatrices(&s, Operation::Sum, 2, 3, 6, {1, 2, 3, 4, 5, 6}, {10, -2, 0, 1, 1, -7});
  quiz_assert(s.status() == Status::Success);
  assert_final_matrix_is(s, 0, {"11", "0", "3", "5", "6", "-1"});
}

QUIZ_CASE(matrices_product) {
  Solution s;
  solveTwoMatrices(&s, Operation::Product, 2, 3, 2, {1, 2, 3, 4, 5, 6}, {7, 8, 9, 10, 11, 12});
  assert_final_matrix_is(s, 0, {"58", "64", "139", "154"});
  // A row by a column, and a column by a row
  solveTwoMatrices(&s, Operation::Product, 1, 3, 1, {1, -2, 3}, {4, 5, 6});
  assert_final_matrix_is(s, 0, {"12"});
  solveTwoMatrices(&s, Operation::Product, 2, 1, 3, {2, -1}, {1, 0, 5});
  quiz_assert(s.finalMatrix().numberOfRows() == 2 && s.finalMatrix().numberOfColumns() == 3);
  assert_final_matrix_is(s, 0, {"2", "0", "10", "-1", "0", "-5"});
}

QUIZ_CASE(matrices_reduced_form) {
  Solution s;
  solve(&s, Operation::ReducedForm, 3, 4, {
    "0", "2", "4", "2",
    "1", "1", "1", "1",
    "1", "3", "5", "3"
  });
  quiz_assert(s.rank() == 2);
  assert_final_matrix_is(s, 0, {
    "1", "0", "-1", "0",
    "0", "1", "2", "1",
    "0", "0", "0", "0"
  });
  solve(&s, Operation::ReducedForm, 2, 2, {"0", "0", "0", "0"});
  quiz_assert(s.rank() == 0 && s.numberOfRowOperations() == 0);
}

QUIZ_CASE(matrices_determinant) {
  Solution s;
  solve(&s, Operation::Determinant, 3, 3, {"2", "0", "1", "1", "3", "2", "1", "1", "1"});
  assert_value_is(s.determinant(), "0");
  solve(&s, Operation::Determinant, 3, 3, {"0", "2", "1", "1", "3", "2", "1/2", "1", "1"});
  quiz_assert(s.determinantChangesSign());
  assert_value_is(s.determinant(), "-1/2");
  solve(&s, Operation::Determinant, 1, 1, {"-7"});
  assert_value_is(s.determinant(), "-7");
  solve(&s, Operation::Determinant, 2, 2, {"1", "2", "2", "4"});
  quiz_assert(s.status() == Status::Singular && s.columnWithoutPivot() == 1);
  assert_value_is(s.determinant(), "0");
}

QUIZ_CASE(matrices_inverse) {
  Solution s;
  solve(&s, Operation::Inverse, 2, 2, {"1", "2", "3", "4"});
  assert_final_matrix_is(s, 2, {"-2", "1", "3/2", "-1/2"});
  solve(&s, Operation::Inverse, 3, 3, {"1", "2", "3", "4", "5", "6", "7", "8", "9"});
  quiz_assert(s.status() == Status::Singular);
  // The Hilbert matrix stays exact and needs the most row operations
  solve(&s, Operation::Inverse, 6, 6, {
    "1", "1/2", "1/3", "1/4", "1/5", "1/6",
    "1/2", "1/3", "1/4", "1/5", "1/6", "1/7",
    "1/3", "1/4", "1/5", "1/6", "1/7", "1/8",
    "1/4", "1/5", "1/6", "1/7", "1/8", "1/9",
    "1/5", "1/6", "1/7", "1/8", "1/9", "1/10",
    "1/6", "1/7", "1/8", "1/9", "1/10", "1/11"
  });
  quiz_assert(s.status() == Status::Success);
  assert_value_is(s.finalMatrix().value(0, 6), "36");
  assert_value_is(s.finalMatrix().value(5, 11), "698544");
}

}

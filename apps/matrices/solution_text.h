#ifndef MATRICES_SOLUTION_TEXT_H
#define MATRICES_SOLUTION_TEXT_H

#include "solution.h"
#include <apps/i18n.h>

namespace Matrices {

/* An element of the lists that display the result and the steps: a line of
 * text and possibly a matrix. */

struct SolutionItem {
  static constexpr int k_textSize = 576;
  static constexpr int k_noteSize = 64;
  char text[k_textSize];
  char note[k_noteSize]; // Why this step is done
  bool hasMatrix;
  bool isDeterminant; // Draw |A| instead of [A]
  int highlightedRow; // Row that has just changed, or -1
  ValueMatrix matrix;
};

// Describe a solution with the words of the user's language

class SolutionText {
public:
  static int NumberOfResults(const Solution * solution);
  static void SetResult(const Solution * solution, int index, SolutionItem * item);
  static int NumberOfSteps(const Solution * solution);
  static void SetStep(const Solution * solution, int index, SolutionItem * item);
  // Name of the unknown of a column
  static void SetUnknownName(int column, char * buffer, int bufferSize);
};

}

#endif

#include "limit_controller.h"
#include <ion/timing.h>
#include <algorithm>
#include <assert.h>
#include <cmath>
#include <string.h>

using namespace Shared;

namespace Sequence {

LimitController::LimitController() :
  TextTableController(nullptr),
  m_rows{},
  m_numberOfRows(0)
{
}

void LimitController::viewWillAppear() {
  setNotes(I18n::Message::LimitNote1, I18n::Message::LimitNote2);
  TextTableController::viewWillAppear();
}

KDCoordinate LimitController::columnWidth(int i) {
  return i == 0 ? k_nameWidth : Ion::Display::Width - k_margin - k_rightMargin - k_nameWidth;
}

void LimitController::addRow(I18n::Message name, I18n::Message value, double number, int precision) {
  assert(m_numberOfRows < k_maxNumberOfRows);
  m_rows[m_numberOfRows++] = {name, value, number, precision};
}

void LimitController::setSequence(Shared::Sequence * sequence, SequenceContext * context) {
  double terms[SequenceAnalysis::k_maxNumberOfTerms];
  int numberOfTerms = 0;
  int firstRank = sequence->initialRank();
  uint64_t start = Ion::Timing::millis();
  while (numberOfTerms < SequenceAnalysis::k_maxNumberOfTerms && Ion::Timing::millis() - start < k_maxComputationTime) {
    terms[numberOfTerms] = sequence->evaluateXYAtParameter(static_cast<double>(firstRank + numberOfTerms), context).x2();
    numberOfTerms++;
  }
  SequenceAnalysis analysis(terms, numberOfTerms, firstRank);

  m_numberOfRows = 0;
  switch (analysis.kind()) {
    case SequenceAnalysis::Kind::Constant:
      addRow(I18n::Message::SeqKind, I18n::Message::SeqConstant);
      break;
    case SequenceAnalysis::Kind::Arithmetic:
      addRow(I18n::Message::SeqKind, I18n::Message::SeqArithmetic);
      addRow(I18n::Message::SeqDifference, I18n::Message::Default, analysis.parameter());
      break;
    case SequenceAnalysis::Kind::Geometric:
      addRow(I18n::Message::SeqKind, I18n::Message::SeqGeometric);
      addRow(I18n::Message::SeqRatio, I18n::Message::Default, analysis.parameter());
      break;
    case SequenceAnalysis::Kind::Other:
      addRow(I18n::Message::SeqKind, I18n::Message::SeqOther);
      break;
    default:
      addRow(I18n::Message::SeqKind, I18n::Message::SeqUnknown);
  }

  constexpr I18n::Message variations[] = {I18n::Message::SeqConstant, I18n::Message::SeqIncreasing, I18n::Message::SeqDecreasing, I18n::Message::SeqNotMonotonic, I18n::Message::SeqUnknown};
  addRow(I18n::Message::SeqVariation, variations[static_cast<int>(analysis.variation())]);

  switch (analysis.limitType()) {
    case SequenceAnalysis::Limit::Finite:
    {
      double limit = analysis.limit();
      double error = analysis.limitError();
      int precision = Poincare::Preferences::LargeNumberOfSignificantDigits;
      if (limit != 0.0 && error > 0.0) {
        // Only the digits that are known
        precision = std::max(1, std::min(precision, static_cast<int>(std::floor(std::log10(std::fabs(limit) / error)))));
      }
      addRow(I18n::Message::SeqLimit, I18n::Message::Default, limit, precision);
      if (error > 1e-12 * std::max(1.0, std::fabs(limit))) {
        addRow(I18n::Message::SeqLimitError, I18n::Message::Default, error, 1);
      }
      break;
    }
    case SequenceAnalysis::Limit::PlusInfinity:
      addRow(I18n::Message::SeqLimit, I18n::Message::Default, INFINITY);
      break;
    case SequenceAnalysis::Limit::MinusInfinity:
      addRow(I18n::Message::SeqLimit, I18n::Message::Default, -INFINITY);
      break;
    case SequenceAnalysis::Limit::None:
      addRow(I18n::Message::SeqLimit, I18n::Message::SeqNoLimit);
      break;
    default:
      addRow(I18n::Message::SeqLimit, I18n::Message::SeqUnknown);
  }
}

void LimitController::cellText(int i, int j, char * buffer) {
  const Row & row = m_rows[j];
  if (i == 0) {
    strlcpy(buffer, I18n::translate(row.name), k_textSize);
  } else if (row.value != I18n::Message::Default) {
    strlcpy(buffer, I18n::translate(row.value), k_textSize);
  } else if (std::isinf(row.number)) {
    strlcpy(buffer, row.number > 0.0 ? "+∞" : "-∞", k_textSize);
  } else {
    PrintValue(row.number, buffer, row.precision);
  }
}

}

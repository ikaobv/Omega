#include "result_controller.h"
#include <assert.h>
#include <cmath>
#include <string.h>

namespace Probability {

InferenceResultController::InferenceResultController(Inference * inference) :
  TextTableController(nullptr),
  m_rows{},
  m_numberOfRows(0),
  m_inference(inference)
{
}

void InferenceResultController::addRow(I18n::Message name, double value) {
  assert(m_numberOfRows < k_maxNumberOfRows);
  m_rows[m_numberOfRows++] = {name, value};
}

void InferenceResultController::setResult(const Inference::Result & result) {
  m_numberOfRows = 0;
  addRow(I18n::Message::InferenceStatistic, result.statistic);
  if (!std::isnan(result.degreesOfFreedom)) {
    addRow(I18n::Message::InferenceDegrees, result.degreesOfFreedom);
  }
  addRow(I18n::Message::InferencePValue, result.pValue);
  addRow(I18n::Message::InferenceDecision, result.pValue);
  if (!std::isnan(result.estimate)) {
    addRow(I18n::Message::InferenceEstimate, result.estimate);
    addRow(I18n::Message::InferenceConfidence, 100.0 * (1.0 - m_inference->parameter(Inference::Parameter::Significance)));
    addRow(I18n::Message::InferenceLowerBound, result.lowerBound);
    addRow(I18n::Message::InferenceUpperBound, result.upperBound);
  }
  if (result.isApproximationPoor) {
    setNotes(I18n::Message::InferenceSmallCounts1, I18n::Message::InferenceSmallCounts2);
  } else if (m_inference->usesTable()) {
    setNotes(I18n::Message::InferenceChi);
  } else if (std::isnan(result.degreesOfFreedom)) {
    setNotes(I18n::Message::InferenceZ);
  } else {
    setNotes(m_inference->test() == Inference::Test::TwoMeansT ? I18n::Message::InferenceWelch : I18n::Message::InferenceT);
  }
}

void InferenceResultController::cellText(int i, int j, char * buffer) {
  const Row & row = m_rows[j];
  if (i == 0) {
    strlcpy(buffer, I18n::translate(row.name), k_textSize);
  } else if (row.name == I18n::Message::InferenceDecision) {
    bool isRejected = row.value <= m_inference->parameter(Inference::Parameter::Significance);
    strlcpy(buffer, I18n::translate(isRejected ? I18n::Message::InferenceReject : I18n::Message::InferenceKeep), k_textSize);
  } else {
    PrintValue(row.value, buffer);
    if (row.name == I18n::Message::InferenceConfidence) {
      strlcat(buffer, " %", k_textSize);
    }
  }
}

}

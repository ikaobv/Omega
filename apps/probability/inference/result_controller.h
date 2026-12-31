#ifndef PROBABILITY_INFERENCE_RESULT_CONTROLLER_H
#define PROBABILITY_INFERENCE_RESULT_CONTROLLER_H

#include "inference.h"
#include <apps/shared/text_table_controller.h>

namespace Probability {

class InferenceResultController : public Shared::TextTableController {
public:
  InferenceResultController(Inference * inference);
  void setResult(const Inference::Result & result);
  const char * title() override { return I18n::translate(I18n::Message::InferenceResult); }
  int numberOfRows() const override { return m_numberOfRows; }
  int numberOfColumns() const override { return 2; }
  TELEMETRY_ID("InferenceResult");
private:
  static constexpr int k_maxNumberOfRows = 8;
  bool hasTitles() const override { return false; }
  void cellText(int i, int j, char * buffer) override;
  void addRow(I18n::Message name, double value);
  struct Row {
    I18n::Message name;
    double value;
  };
  Row m_rows[k_maxNumberOfRows];
  int m_numberOfRows;
  Inference * m_inference;
};

}

#endif

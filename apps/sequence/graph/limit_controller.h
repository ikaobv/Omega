#ifndef SEQUENCE_LIMIT_CONTROLLER_H
#define SEQUENCE_LIMIT_CONTROLLER_H

#include "sequence_analysis.h"
#include <apps/shared/sequence.h>
#include <apps/shared/text_table_controller.h>

namespace Sequence {

class LimitController : public Shared::TextTableController {
public:
  LimitController();
  void setSequence(Shared::Sequence * sequence, Shared::SequenceContext * context);
  const char * title() override { return I18n::translate(I18n::Message::LimitAndType); }
  void viewWillAppear() override;
  int numberOfRows() const override { return m_numberOfRows; }
  int numberOfColumns() const override { return 2; }
  KDCoordinate columnWidth(int i) override;
  TELEMETRY_ID("SequenceLimit");
private:
  static constexpr KDCoordinate k_nameWidth = 135;
  static constexpr int k_maxNumberOfRows = 5;
  // So that slow sequences don't freeze the calculator
  static constexpr int k_maxComputationTime = 1500; // ms
  bool hasTitles() const override { return false; }
  void cellText(int i, int j, char * buffer) override;
  void addRow(I18n::Message name, I18n::Message value, double number = 0.0, int precision = Poincare::Preferences::LargeNumberOfSignificantDigits);
  struct Row {
    I18n::Message name;
    I18n::Message value; // Default if it's a number
    double number;
    int precision;
  };
  Row m_rows[k_maxNumberOfRows];
  int m_numberOfRows;
};

}

#endif

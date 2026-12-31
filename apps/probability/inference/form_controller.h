#ifndef PROBABILITY_INFERENCE_FORM_CONTROLLER_H
#define PROBABILITY_INFERENCE_FORM_CONTROLLER_H

#include "inference.h"
#include "result_controller.h"
#include "table_controller.h"
#include <apps/shared/float_parameter_controller.h>

namespace Statistics {
class Store;
}

namespace Probability {

// The data of the current test
class InferenceFormController : public Shared::FloatParameterController<double>, public SelectableTableViewDelegate {
public:
  InferenceFormController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, Inference * inference);
  void willOpenTest();
  // ViewController
  View * view() override { return &m_contentView; }
  const char * title() override;
  void viewWillAppear() override;
  TELEMETRY_ID("InferenceForm");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  // ListViewDataSource
  int numberOfRows() const override { return m_numberOfRows + 1; }
  int typeAtLocation(int i, int j) override;
  int reusableCellCount(int type) override;
  HighlightCell * reusableCell(int index, int type) override;
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
  // SelectableTableViewDelegate
  void tableViewDidChangeSelection(SelectableTableView * t, int previousSelectedCellX, int previousSelectedCellY, bool withinTemporarySelection = false) override;
private:
  static constexpr int k_choiceCellType = 2;
  static constexpr int k_maxNumberOfRows = 10;
  static constexpr int k_maxNumberOfParameterCells = 8;
  static constexpr int k_maxNumberOfChoiceCells = 3;

  enum class RowType : uint8_t {
    Parameter,
    Series, // Where the data of a sample come from
    Table,
    Alternative
  };
  struct Row {
    RowType type;
    int8_t index; // That of the parameter, or of the sample
  };

  class ContentView : public View {
  public:
    ContentView(SelectableTableView * selectableTableView);
    void setDefinition(I18n::Message definition) { m_definitionView.setMessage(definition); }
  private:
    static constexpr KDCoordinate k_definitionHeight = 20;
    int numberOfSubviews() const override { return 2; }
    View * subviewAtIndex(int index) override { return index == 0 ? static_cast<View *>(m_selectableTableView) : &m_definitionView; }
    void layoutSubviews(bool force = false) override;
    SelectableTableView * m_selectableTableView;
    MessageTextView m_definitionView;
  };

  static Statistics::Store * StatisticsStore();
  void addRow(RowType type, int index = 0);
  void addRow(Inference::Parameter parameter) { addRow(RowType::Parameter, static_cast<int>(parameter)); }
  I18n::Message rowName(Row row) const;
  I18n::Message rowDefinition(Row row) const;
  void reloadDefinition();
  void chooseNextSeries(int sample);
  bool loadSeries(int sample);
  bool usesSampleDeviation() const { return m_inference->test() == Inference::Test::MeanT || m_inference->test() == Inference::Test::TwoMeansT; }
  // FloatParameterController
  double parameterAtIndex(int index) override;
  bool setParameterAtIndex(int parameterIndex, double f) override;
  int reusableParameterCellCount(int type) override { return k_maxNumberOfParameterCells; }
  HighlightCell * reusableParameterCell(int index, int type) override { return m_parameterCells + index; }
  void buttonAction() override;

  Inference * m_inference;
  ContentView m_contentView;
  MessageTableCellWithEditableText m_parameterCells[k_maxNumberOfParameterCells];
  MessageTableCellWithBuffer m_choiceCells[k_maxNumberOfChoiceCells];
  Row m_rows[k_maxNumberOfRows];
  int m_numberOfRows;
  InferenceTableController m_tableController;
  InferenceResultController m_resultController;
};

}

#endif

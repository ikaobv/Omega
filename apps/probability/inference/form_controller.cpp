#include "form_controller.h"
#include "menu_controller.h"
#include <apps/apps_container.h>
#include <apps/statistics/app.h>
#include <assert.h>
#include <cmath>

namespace Probability {

typedef Inference::Parameter Parameter;

/* Content view */

InferenceFormController::ContentView::ContentView(SelectableTableView * selectableTableView) :
  m_selectableTableView(selectableTableView),
  m_definitionView(KDFont::SmallFont, I18n::Message::Default, 0.5f, 0.5f, Palette::PrimaryText, Palette::BackgroundApps)
{
}

void InferenceFormController::ContentView::layoutSubviews(bool force) {
  KDCoordinate tableHeight = bounds().height() - k_definitionHeight;
  m_selectableTableView->setFrame(KDRect(0, 0, bounds().width(), tableHeight), force);
  m_definitionView.setFrame(KDRect(0, tableHeight, bounds().width(), k_definitionHeight), force);
}

/* Controller */

InferenceFormController::InferenceFormController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, Inference * inference) :
  FloatParameterController<double>(parentResponder),
  m_inference(inference),
  m_contentView(&m_selectableTableView),
  m_parameterCells{},
  m_choiceCells{},
  m_rows{},
  m_numberOfRows(0),
  m_tableController(inputEventHandlerDelegate, inference),
  m_resultController(inference)
{
  m_okButton.setMessage(I18n::Message::InferenceCompute);
  m_selectableTableView.setDelegate(this);
  for (MessageTableCellWithEditableText & cell : m_parameterCells) {
    cell.setParentResponder(&m_selectableTableView);
    cell.textField()->setDelegates(inputEventHandlerDelegate, this);
  }
  for (MessageTableCellWithBuffer & cell : m_choiceCells) {
    cell.setAccessoryFont(KDFont::SmallFont);
  }
}

void InferenceFormController::addRow(RowType type, int index) {
  assert(m_numberOfRows < k_maxNumberOfRows);
  m_rows[m_numberOfRows++] = {type, static_cast<int8_t>(index)};
}

void InferenceFormController::willOpenTest() {
  m_numberOfRows = 0;
  Inference::Test test = m_inference->test();
  switch (test) {
    case Inference::Test::MeanZ:
    case Inference::Test::MeanT:
      addRow(RowType::Series, 0);
      addRow(Parameter::Mean1);
      addRow(usesSampleDeviation() ? Parameter::S1 : Parameter::Sigma1);
      addRow(Parameter::N1);
      addRow(Parameter::Mean0);
      break;
    case Inference::Test::TwoMeansZ:
    case Inference::Test::TwoMeansT:
      addRow(RowType::Series, 0);
      addRow(Parameter::Mean1);
      addRow(usesSampleDeviation() ? Parameter::S1 : Parameter::Sigma1);
      addRow(Parameter::N1);
      addRow(RowType::Series, 1);
      addRow(Parameter::Mean2);
      addRow(usesSampleDeviation() ? Parameter::S2 : Parameter::Sigma2);
      addRow(Parameter::N2);
      break;
    case Inference::Test::Proportion:
      addRow(Parameter::Successes1);
      addRow(Parameter::N1);
      addRow(Parameter::Proportion0);
      break;
    case Inference::Test::TwoProportions:
      addRow(Parameter::Successes1);
      addRow(Parameter::N1);
      addRow(Parameter::Successes2);
      addRow(Parameter::N2);
      break;
    default:
      addRow(RowType::Table);
  }
  if (!m_inference->usesTable()) {
    addRow(RowType::Alternative);
  }
  addRow(Parameter::Significance);
  for (int i = 0; i < m_numberOfRows; i++) {
    // The data may have changed since the last time
    if (m_rows[i].type == RowType::Series && m_inference->series(m_rows[i].index) >= 0) {
      loadSeries(m_rows[i].index);
    }
  }
  selectCellAtLocation(0, 0);
}

const char * InferenceFormController::title() {
  return I18n::translate(InferenceMenuController::TestName(m_inference->test()));
}

void InferenceFormController::viewWillAppear() {
  FloatParameterController<double>::viewWillAppear();
  reloadDefinition();
}

/* Rows */

I18n::Message InferenceFormController::rowName(Row row) const {
  bool hasTwoSamples = m_inference->test() == Inference::Test::TwoMeansZ || m_inference->test() == Inference::Test::TwoMeansT || m_inference->test() == Inference::Test::TwoProportions;
  switch (row.type) {
    case RowType::Series:
      return !hasTwoSamples ? I18n::Message::InferenceData : (row.index == 0 ? I18n::Message::InferenceData1 : I18n::Message::InferenceData2);
    case RowType::Table:
      return I18n::Message::InferenceTable;
    case RowType::Alternative:
      return I18n::Message::InferenceAlternative;
    default:
      break;
  }
  switch (static_cast<Parameter>(row.index)) {
    case Parameter::Mean1:
      return hasTwoSamples ? I18n::Message::InferenceX1 : I18n::Message::InferenceX;
    case Parameter::Mean2:
      return I18n::Message::InferenceX2;
    case Parameter::Sigma1:
      return hasTwoSamples ? I18n::Message::InferenceSigma1 : I18n::Message::InferenceSigma;
    case Parameter::Sigma2:
      return I18n::Message::InferenceSigma2;
    case Parameter::S1:
      return hasTwoSamples ? I18n::Message::InferenceS1 : I18n::Message::InferenceS;
    case Parameter::S2:
      return I18n::Message::InferenceS2;
    case Parameter::N1:
      return hasTwoSamples ? I18n::Message::InferenceN1 : I18n::Message::InferenceN;
    case Parameter::N2:
      return I18n::Message::InferenceN2;
    case Parameter::Successes1:
      return hasTwoSamples ? I18n::Message::InferenceSuccesses1 : I18n::Message::InferenceSuccesses;
    case Parameter::Successes2:
      return I18n::Message::InferenceSuccesses2;
    case Parameter::Mean0:
      return I18n::Message::InferenceMu0;
    case Parameter::Proportion0:
      return I18n::Message::InferenceP0;
    default:
      return I18n::Message::InferenceSignificance;
  }
}

I18n::Message InferenceFormController::rowDefinition(Row row) const {
  switch (row.type) {
    case RowType::Series:
      return I18n::Message::InferenceDataDefinition;
    case RowType::Table:
      return I18n::Message::InferenceTableDefinition;
    case RowType::Alternative:
      return I18n::Message::InferenceAlternativeDefinition;
    default:
      break;
  }
  switch (static_cast<Parameter>(row.index)) {
    case Parameter::Mean1:
    case Parameter::Mean2:
      return I18n::Message::InferenceMeanDefinition;
    case Parameter::Sigma1:
    case Parameter::Sigma2:
      return I18n::Message::InferenceSigmaDefinition;
    case Parameter::S1:
    case Parameter::S2:
      return I18n::Message::InferenceSDefinition;
    case Parameter::N1:
    case Parameter::N2:
      return I18n::Message::InferenceSizeDefinition;
    case Parameter::Successes1:
    case Parameter::Successes2:
      return I18n::Message::InferenceSuccessesDefinition;
    case Parameter::Mean0:
      return I18n::Message::InferenceMean0Definition;
    case Parameter::Proportion0:
      return I18n::Message::InferenceProportion0Definition;
    default:
      return m_inference->usesTable() ? I18n::Message::Default : I18n::Message::InferenceSignificanceDefinition;
  }
}

void InferenceFormController::reloadDefinition() {
  int row = selectedRow();
  m_contentView.setDefinition(row >= 0 && row < m_numberOfRows ? rowDefinition(m_rows[row]) : I18n::Message::Default);
}

void InferenceFormController::tableViewDidChangeSelection(SelectableTableView * t, int previousSelectedCellX, int previousSelectedCellY, bool withinTemporarySelection) {
  if (!withinTemporarySelection) {
    reloadDefinition();
  }
}

int InferenceFormController::typeAtLocation(int i, int j) {
  return j < m_numberOfRows && m_rows[j].type != RowType::Parameter ? k_choiceCellType : FloatParameterController<double>::typeAtLocation(i, j);
}

int InferenceFormController::reusableCellCount(int type) {
  return type == k_choiceCellType ? k_maxNumberOfChoiceCells : FloatParameterController<double>::reusableCellCount(type);
}

HighlightCell * InferenceFormController::reusableCell(int index, int type) {
  return type == k_choiceCellType ? m_choiceCells + index : FloatParameterController<double>::reusableCell(index, type);
}

void InferenceFormController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  if (index == m_numberOfRows) {
    return;
  }
  Row row = m_rows[index];
  static_cast<MessageTableCell *>(row.type == RowType::Parameter ? static_cast<MessageTableCell *>(static_cast<MessageTableCellWithEditableText *>(cell)) : static_cast<MessageTableCellWithBuffer *>(cell))->setMessage(rowName(row));
  if (row.type == RowType::Parameter) {
    FloatParameterController<double>::willDisplayCellForIndex(cell, index);
    return;
  }
  I18n::Message value;
  if (row.type == RowType::Series) {
    constexpr I18n::Message names[] = {I18n::Message::InferenceByHand, I18n::Message::InferenceV1, I18n::Message::InferenceV2, I18n::Message::InferenceV3};
    value = names[m_inference->series(row.index) + 1];
  } else if (row.type == RowType::Alternative) {
    constexpr I18n::Message names[] = {I18n::Message::InferenceDifferent, I18n::Message::InferenceLess, I18n::Message::InferenceGreater};
    value = names[static_cast<int>(m_inference->alternative())];
  } else {
    value = I18n::Message::InferenceEdit;
  }
  static_cast<MessageTableCellWithBuffer *>(cell)->setAccessoryText(I18n::translate(value));
}

/* Parameters */

double InferenceFormController::parameterAtIndex(int index) {
  assert(m_rows[index].type == RowType::Parameter);
  return m_inference->parameter(static_cast<Parameter>(m_rows[index].index));
}

bool InferenceFormController::setParameterAtIndex(int parameterIndex, double f) {
  assert(m_rows[parameterIndex].type == RowType::Parameter);
  Parameter parameter = static_cast<Parameter>(m_rows[parameterIndex].index);
  if (!m_inference->setParameter(parameter, f)) {
    Container::activeApp()->displayWarning(I18n::Message::ForbiddenValue);
    return false;
  }
  // The series doesn't match any more, except for what it doesn't provide
  if (parameter == Parameter::Mean1 || parameter == Parameter::S1 || parameter == Parameter::N1) {
    m_inference->setSeries(0, -1);
  } else if (parameter == Parameter::Mean2 || parameter == Parameter::S2 || parameter == Parameter::N2) {
    m_inference->setSeries(1, -1);
  }
  return true;
}

/* The other app isn't running, but its data are always there. */
Statistics::Store * InferenceFormController::StatisticsStore() {
  AppsContainer * container = AppsContainer::sharedAppsContainer();
  for (int i = 0; i < container->numberOfApps(); i++) {
    App::Snapshot * snapshot = container->appSnapshotAtIndex(i);
    if (snapshot->descriptor()->name() == I18n::Message::StatsApp) {
      return static_cast<Statistics::App::Snapshot *>(snapshot)->store();
    }
  }
  return nullptr;
}

bool InferenceFormController::loadSeries(int sample) {
  int series = m_inference->series(sample);
  Statistics::Store * store = StatisticsStore();
  bool success = store != nullptr && !store->seriesIsEmpty(series)
    && m_inference->setParameter(sample == 0 ? Parameter::N1 : Parameter::N2, store->sumOfOccurrences(series))
    && (!usesSampleDeviation() || m_inference->setParameter(sample == 0 ? Parameter::S1 : Parameter::S2, store->sampleStandardDeviation(series)))
    && m_inference->setParameter(sample == 0 ? Parameter::Mean1 : Parameter::Mean2, store->mean(series));
  if (!success) {
    m_inference->setSeries(sample, -1);
  }
  return success;
}

void InferenceFormController::chooseNextSeries(int sample) {
  int previousSeries = m_inference->series(sample);
  for (int series = previousSeries + 1; series < Statistics::Store::k_numberOfSeries; series++) {
    m_inference->setSeries(sample, series);
    if (loadSeries(sample)) {
      return;
    }
  }
  m_inference->setSeries(sample, -1);
  if (previousSeries < 0) {
    Container::activeApp()->displayWarning(I18n::Message::InferenceNoData1, I18n::Message::InferenceNoData2);
  }
}

bool InferenceFormController::handleEvent(Ion::Events::Event event) {
  int row = selectedRow();
  bool isValidating = event == Ion::Events::OK || event == Ion::Events::EXE;
  if ((isValidating || event == Ion::Events::Right) && row >= 0 && row < m_numberOfRows) {
    switch (m_rows[row].type) {
      case RowType::Table:
        stackController()->push(&m_tableController);
        return true;
      case RowType::Series:
        if (!isValidating) {
          return false;
        }
        chooseNextSeries(m_rows[row].index);
        break;
      case RowType::Alternative:
        if (!isValidating) {
          return false;
        }
        m_inference->setAlternative(static_cast<Inference::Alternative>((static_cast<int>(m_inference->alternative()) + 1) % Inference::k_numberOfAlternatives));
        break;
      default:
        return false;
    }
    m_selectableTableView.reloadData();
    return true;
  }
  if (event == Ion::Events::Left) {
    stackController()->pop();
    return true;
  }
  return FloatParameterController<double>::handleEvent(event);
}

void InferenceFormController::buttonAction() {
  if (m_inference->usesTable()) {
    int numberOfRows, numberOfColumns;
    Inference::TableStatus status = m_inference->tableStatus(&numberOfRows, &numberOfColumns);
    if (status == Inference::TableStatus::Incomplete) {
      Container::activeApp()->displayWarning(I18n::Message::InferenceIncomplete1, I18n::Message::InferenceIncomplete2);
      return;
    }
    if (status == Inference::TableStatus::DifferentTotals) {
      Container::activeApp()->displayWarning(I18n::Message::InferenceTotals1, I18n::Message::InferenceTotals2);
      return;
    }
  }
  Inference::Result result = m_inference->compute();
  if (std::isnan(result.statistic) || std::isnan(result.pValue)) {
    Container::activeApp()->displayWarning(I18n::Message::UndefinedValue);
    return;
  }
  m_resultController.setResult(result);
  stackController()->push(&m_resultController);
}

}

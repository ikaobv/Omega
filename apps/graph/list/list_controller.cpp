#include "list_controller.h"
#include "../app.h"
#include <apps/constant.h>
#include <apps/i18n.h>
#include <apps/shared/poincare_helpers.h>
#include <assert.h>
#include <escher/metric.h>
#include <apps/apps_container.h>

using namespace Shared;

namespace Graph {

ListController::ListController(Responder * parentResponder, ButtonRowController * header, ButtonRowController * footer, InputEventHandlerDelegate * inputEventHandlerDelegate) :
  Shared::FunctionListController(parentResponder, header, footer, I18n::Message::AddFunction),
  m_functionTitleCells{ //TODO find better initialization
    TextFieldFunctionTitleCell(this),
    TextFieldFunctionTitleCell(this),
    TextFieldFunctionTitleCell(this),
    TextFieldFunctionTitleCell(this),
    TextFieldFunctionTitleCell(this),
  },
  m_expressionCells{},
  m_parameterController(this, this, I18n::Message::FunctionColor, I18n::Message::DeleteFunction, inputEventHandlerDelegate)
#if GRAPH_SURFACES
  , m_surfacesButton(this, I18n::Message::SurfacesButton, Invocation([](void * context, void * sender) {
      static_cast<ListController *>(context)->openSurfaces();
      return true;
    }, this), KDFont::SmallFont, Palette::ButtonText),
  m_plotTypeToSet(ContinuousFunction::PlotType::Cartesian),
  m_hasPlotTypeToSet(false)
#endif
{
#if GRAPH_SURFACES
  // Shorter labels to make room for the third button
  m_plotButton.setMessage(I18n::Message::CurvesButton);
  m_valuesButton.setMessage(I18n::Message::ValuesTab);
#endif
  for (int i = 0; i < k_maxNumberOfDisplayableRows; i++) {
    m_expressionCells[i].setLeftMargin(k_expressionMargin);
  }
}

const char * ListController::title() {
  return I18n::translate(I18n::Message::FunctionTab);
}

#if GRAPH_SURFACES
int ListController::numberOfButtons(ButtonRowController::Position position) const {
  return position == ButtonRowController::Position::Bottom ? 3 : 0;
}

Button * ListController::buttonAtIndex(int index, ButtonRowController::Position position) const {
  if (position == ButtonRowController::Position::Top) {
    return nullptr;
  }
  const Button * buttons[] = {&m_plotButton, &m_surfacesButton, &m_valuesButton};
  return const_cast<Button *>(buttons[index]);
}

bool ListController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Toolbox && selectedRow() >= 0 && isAddEmptyRow(selectedRow())) {
    int previousNumberOfModels = modelStore()->numberOfModels();
    addEmptyModel();
    if (modelStore()->numberOfModels() > previousNumberOfModels) {
      // The new function is being edited
      Container::activeApp()->processEvent(event);
    }
    return true;
  }
  return Shared::FunctionListController::handleEvent(event);
}

void ListController::didEnterResponderChain(Responder * previousFirstResponder) {
  // The edition is over, or has been aborted
  resetPlotTypeToSet();
  Shared::FunctionListController::didEnterResponderChain(previousFirstResponder);
}

bool ListController::editSelectedRecordWithText(const char * text) {
  /* Equations can only be drawn as surfaces: do not require the user to choose
   * the right type first. Those that give z are better drawn as functions of x
   * and y, whose vertical scale is adapted to the values. */
  constexpr int functionTextSize = Constant::MaxSerializedExpressionSize;
  char functionText[functionTextSize]; // Has to be in the same scope as text
  App * app = App::app();
  Poincare::Expression e = Poincare::Expression::Parse(text, app->localContext());
  Ion::Storage::Record record = modelStore()->recordAtIndex(modelIndexForRow(selectedRow()));
  if (!e.isUninitialized() && e.type() == Poincare::ExpressionNode::Type::Equal) {
    ExpiringPointer<ContinuousFunction> function = modelStore()->modelForRecord(record);
    bool isFunctionOfXY = SurfaceFunction::EquationGivesZ(e);
    function->setPlotType(isFunctionOfXY ? ContinuousFunction::PlotType::Surface : ContinuousFunction::PlotType::EquationSurface, Poincare::Preferences::sharedPreferences()->angleUnit(), app->localContext());
    if (isFunctionOfXY) {
      PoincareHelpers::Serialize(e.childAtIndex(1), functionText, functionTextSize);
      text = functionText;
    }
  } else if (m_hasPlotTypeToSet) {
    modelStore()->modelForRecord(record)->setPlotType(m_plotTypeToSet, Poincare::Preferences::sharedPreferences()->angleUnit(), app->localContext());
  }
  bool result = Shared::FunctionListController::editSelectedRecordWithText(text);
  computeTitlesColumnWidth();
  return result;
}

void ListController::openSurfaces() {
  ContinuousFunctionStore * store = modelStore();
  if (store->numberOfActiveSurfaces() == 0) {
    Ion::Storage::Record::ErrorStatus error = store->addEmptyModel();
    if (error == Ion::Storage::Record::ErrorStatus::NotEnoughSpaceAvailable) {
      return;
    }
    assert(error == Ion::Storage::Record::ErrorStatus::None);
    Ion::Storage::Record record = store->recordAtIndex(store->numberOfModels() - 1);
    store->modelForRecord(record)->setPlotType(ContinuousFunction::PlotType::Surface, Poincare::Preferences::sharedPreferences()->angleUnit(), App::app()->localContext());
    didChangeModelsList();
    selectableTableView()->reloadData(false);
  }
  constexpr int k_surfacesTab = 3;
  tabController()->setActiveTab(k_surfacesTab);
}
#endif

void ListController::renameSelectedFunction() {
  assert(selectedColumn() == 0);
  assert(selectedRow() >= 0 && selectedRow() < numberOfRows()-1); // TODO change if sometimes the addFunction row is not displayed

  // Increase the size of the name column
  computeTitlesColumnWidth(true);
  selectableTableView()->reloadData();

  AppsContainer::sharedAppsContainer()->setShiftAlphaStatus(Ion::Events::ShiftAlphaStatus::AlphaLock);
  TextFieldFunctionTitleCell * selectedTitleCell = (TextFieldFunctionTitleCell *)(selectableTableView()->selectedCell());
  selectedTitleCell->setHorizontalAlignment(1.0f);
  Container::activeApp()->setFirstResponder(selectedTitleCell);
  selectedTitleCell->setEditing(true);
}

bool ListController::textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) {
  assert(textField != nullptr);
  // Compute the new name
  size_t textLength = strlen(text);
  size_t argumentLength = Function::ArgumentByteLength(text);
  constexpr int maxBaseNameSize = Function::k_maxNameWithArgumentSize;
  char baseName[maxBaseNameSize];
  if (textLength <= argumentLength) {
    // The user entered an empty name. Use a default function name.
    ContinuousFunction::DefaultName(baseName, maxBaseNameSize);
    /* We don't need to update the textfield edited text here because we are
     * sure that the default name is compliant. It will thus lead to the end of
     * edition and its content will be reloaded by willDisplayTitleCellAtIndex. */
  } else {
    assert(argumentLength <= textLength + 1);
    strlcpy(baseName, text, textLength - argumentLength + 1);
  }

  // Delete any variable with the same name
  GlobalContext::DestroyRecordsBaseNamedWithoutExtension(baseName, Ion::Storage::funcExtension);

  // Set the name
  Function::NameNotCompliantError nameError = Function::BaseNameCompliant(baseName);
  Ion::Storage::Record::ErrorStatus error = nameError == Function::NameNotCompliantError::None ? modelStore()->recordAtIndex(m_selectableTableView.selectedRow()).setBaseNameWithExtension(baseName, Ion::Storage::funcExtension) : Ion::Storage::Record::ErrorStatus::NonCompliantName;

  // Handle any error
  if (error == Ion::Storage::Record::ErrorStatus::None) {
    bool selectTab = false;
    textField->setEditing(false);
    computeTitlesColumnWidth();
    int currentRow = m_selectableTableView.selectedRow();
    if (event == Ion::Events::Down && currentRow < numberOfRows() - 1) {
      m_selectableTableView.selectCellAtLocation(m_selectableTableView.selectedColumn(), currentRow + 1);
    } else if (event == Ion::Events::Up) {
      if (currentRow > 0) {
        m_selectableTableView.selectCellAtLocation(m_selectableTableView.selectedColumn(), currentRow - 1);
      } else {
        selectTab = true;
      }
    }
    m_selectableTableView.selectedCell()->setHighlighted(true);
    m_selectableTableView.reloadData();
    Container::activeApp()->setFirstResponder(&m_selectableTableView);
    if (selectTab) {
      m_selectableTableView.parentResponder()->handleEvent(event);
    }
    AppsContainer::sharedAppsContainer()->setShiftAlphaStatus(Ion::Events::ShiftAlphaStatus::Default);
    return true;
  } else if (error == Ion::Storage::Record::ErrorStatus::NameTaken) {
    Container::activeApp()->displayWarning(I18n::Message::NameTaken);
  } else if (error == Ion::Storage::Record::ErrorStatus::NonCompliantName) {
    assert(nameError != Function::NameNotCompliantError::None);
    if (nameError == Function::NameNotCompliantError::CharacterNotAllowed) {
      Container::activeApp()->displayWarning(I18n::Message::AllowedCharactersAZaz09);
    } else if (nameError == Function::NameNotCompliantError::NameCannotStartWithNumber) {
      Container::activeApp()->displayWarning(I18n::Message::NameCannotStartWithNumber);
    } else {
      assert(nameError == Function::NameNotCompliantError::ReservedName);
      Container::activeApp()->displayWarning(I18n::Message::ReservedName);
    }
  } else {
    assert(error == Ion::Storage::Record::ErrorStatus::NotEnoughSpaceAvailable);
    Container::activeApp()->displayWarning(I18n::Message::NameTooLong);
  }
  textField->setEditing(true);
  return false;
}

bool ListController::textFieldDidAbortEditing(TextField * textField) {
  assert(textField != nullptr);
  // Put the name column back to normal size
  computeTitlesColumnWidth();
  selectableTableView()->reloadData();
  ExpiringPointer<ContinuousFunction> function = modelStore()->modelForRecord(modelStore()->recordAtIndex(selectedRow()));
  setFunctionNameInTextField(function, textField);
  m_selectableTableView.selectedCell()->setHighlighted(true);
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
  AppsContainer::sharedAppsContainer()->setShiftAlphaStatus(Ion::Events::ShiftAlphaStatus::Default);
  return true;
}

bool ListController::textFieldShouldFinishEditing(TextField * textField, Ion::Events::Event event) {
  return event == Ion::Events::Up || event == Ion::Events::Down || Shared::TextFieldDelegate::textFieldShouldFinishEditing(textField, event);
}

bool ListController::textFieldDidReceiveEvent(TextField * textField, Ion::Events::Event event) {
  assert(textField != nullptr);
  if (textField->isEditing() && textField->shouldFinishEditing(event)) {
    return false;
  }
  return Shared::TextFieldDelegate::textFieldDidReceiveEvent(textField, event);
}

Shared::ListParameterController * ListController::parameterController() {
  return &m_parameterController;
}

int ListController::maxNumberOfDisplayableRows() {
  return k_maxNumberOfDisplayableRows;
}

FunctionTitleCell * ListController::titleCells(int index) {
  assert(index >= 0 && index < k_maxNumberOfDisplayableRows);
  return &m_functionTitleCells[index];
}

HighlightCell * ListController::expressionCells(int index) {
  assert(index >= 0 && index < k_maxNumberOfDisplayableRows);
  return &m_expressionCells[index];
}

void ListController::willDisplayTitleCellAtIndex(HighlightCell * cell, int j) {
  assert(cell != nullptr);
  assert(j >= 0 && j < modelStore()->numberOfModels());
  TextFieldFunctionTitleCell * titleCell = static_cast<TextFieldFunctionTitleCell *>(cell);
  // Update the corresponding expression cell in order to get the baseline
  ExpressionModelListController::willDisplayExpressionCellAtIndex(m_selectableTableView.cellAtLocation(1, j), j);
  titleCell->setBaseline(baseline(j));
  if (!titleCell->isEditing()) {
    // Set name and color if the name is not being edited
    ExpiringPointer<ContinuousFunction> function = modelStore()->modelForRecord(modelStore()->recordAtIndex(j));
    setFunctionNameInTextField(function, titleCell->textField());
    static constexpr const char * k_equationSeparator = ":";
    static constexpr const char * k_functionSeparator = "=";
    titleCell->setSeparator(function->isEquation() ? k_equationSeparator : k_functionSeparator);
    KDColor functionNameColor = function->isActive() ? function->color() : Palette::SecondaryText;
    titleCell->setColor(functionNameColor);
  }
}

void ListController::willDisplayExpressionCellAtIndex(HighlightCell * cell, int j) {
  assert(cell != nullptr);
  assert(j >= 0 && j < modelStore()->numberOfModels());
  Shared::FunctionListController::willDisplayExpressionCellAtIndex(cell, j);
  FunctionExpressionCell * myCell = (FunctionExpressionCell *)cell;
  ExpiringPointer<ContinuousFunction> f = modelStore()->modelForRecord(modelStore()->recordAtIndex(j));
  KDColor textColor = f->isActive() ? Palette::PrimaryText : Palette::SecondaryText;
  myCell->setTextColor(textColor);
}

void ListController::setFunctionNameInTextField(ExpiringPointer<ContinuousFunction> function, TextField * textField) {
  assert(textField != nullptr);
  char bufferName[BufferTextView::k_maxNumberOfChar];
  function->nameWithArgument(bufferName, BufferTextView::k_maxNumberOfChar);
  /* Cells are reused: the extension must never be longer than the text, and its
   * length depends on the type of the function. */
  static_cast<TextFieldWithMaxLengthAndExtension *>(textField)->setExtensionLength(Function::ArgumentByteLength(bufferName));
  textField->setText(bufferName);
}

ContinuousFunctionStore * ListController::modelStore() {
  return App::app()->functionStore();
}

}

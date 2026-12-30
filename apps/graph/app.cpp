#include "app.h"
#include "../apps_container.h"
#include "graph_icon.h"
#include "list/equation_library.h"
#include <apps/i18n.h>
#include <apps/saved_session.h>

using namespace Poincare;
using namespace Shared;

namespace Graph {

I18n::Message App::Descriptor::name() {
  return I18n::Message::FunctionApp;
}

I18n::Message App::Descriptor::upperName() {
  return I18n::Message::FunctionAppCapital;
}

App::Descriptor::ExaminationLevel App::Descriptor::examinationLevel() {
  return App::Descriptor::ExaminationLevel::Strict;
}

const Image * App::Descriptor::icon() {
  return ImageStore::GraphIcon;
}

App::Snapshot::Snapshot() :
  Shared::FunctionApp::Snapshot::Snapshot(),
  m_functionStore(),
  m_graphRange()
{
}

App * App::Snapshot::unpack(Container * container) {
  return new (container->currentAppBuffer()) App(this);
}

void App::Snapshot::reset() {
  Shared::FunctionApp::Snapshot::reset();
  for (int i = 0; i < Shared::ContinuousFunction::k_numberOfPlotTypes; i++) {
    m_interval[i].reset();
  }
#if GRAPH_SURFACES
  m_surfaceWindow = SurfaceWindow();
  m_surfaceCamera = SurfaceCamera();
#endif
}

#if ION_SAVED_FILES
void App::Snapshot::save(SessionText * text) {
  for (int i = 0; i < Shared::ContinuousFunction::k_numberOfPlotTypes; i++) {
    text->addInterval("function-table", i, m_interval + i);
  }
}

bool App::Snapshot::restore(SessionLine * line) {
  int i;
  return line->is("function-table") && line->read(&i, 0, Shared::ContinuousFunction::k_numberOfPlotTypes - 1) && line->readInterval(m_interval + i);
}
#endif

App::Descriptor * App::Snapshot::descriptor() {
  static Descriptor descriptor;
  return &descriptor;
}

void App::Snapshot::tidy() {
  m_functionStore.tidy();
  m_graphRange.setDelegate(nullptr);
}

App::App(Snapshot * snapshot) :
  FunctionApp(snapshot, &m_inputViewController),
  m_listController(&m_listFooter, &m_listHeader, &m_listFooter, this),
  m_listFooter(&m_listHeader, &m_listController, &m_listController, ButtonRowController::Position::Bottom, ButtonRowController::Style::EmbossedGray),
  m_listHeader(&m_listStackViewController, &m_listFooter, &m_listController),
  m_listStackViewController(&m_tabViewController, &m_listHeader),
  m_graphController(&m_graphAlternateEmptyViewController, this, snapshot->graphRange(), snapshot->cursor(), snapshot->indexFunctionSelectedByCursor(), snapshot->rangeVersion(), &m_graphHeader),
  m_graphAlternateEmptyViewController(&m_graphHeader, &m_graphController, &m_graphController),
  m_graphHeader(&m_graphStackViewController, &m_graphAlternateEmptyViewController, &m_graphController),
  m_graphStackViewController(&m_tabViewController, &m_graphHeader),
  m_valuesController(&m_valuesAlternateEmptyViewController, this, &m_valuesHeader),
  m_valuesAlternateEmptyViewController(&m_valuesHeader, &m_valuesController, &m_valuesController),
  m_valuesHeader(&m_valuesStackViewController, &m_valuesAlternateEmptyViewController, &m_valuesController),
  m_valuesStackViewController(&m_tabViewController, &m_valuesHeader),
#if GRAPH_SURFACES
  m_surfaceController(&m_surfaceAlternateEmptyViewController, snapshot->surfaceWindow(), snapshot->surfaceCamera()),
  m_surfaceAlternateEmptyViewController(&m_tabViewController, &m_surfaceController, &m_surfaceController),
  m_tabViewController(&m_inputViewController, snapshot, &m_listStackViewController, &m_graphStackViewController, &m_valuesStackViewController, &m_surfaceAlternateEmptyViewController),
#else
  m_tabViewController(&m_inputViewController, snapshot, &m_listStackViewController, &m_graphStackViewController, &m_valuesStackViewController),
#endif
  m_inputViewController(&m_modalViewController, &m_tabViewController, this, this, this)
{
}

#if GRAPH_SURFACES
bool App::processEvent(Ion::Events::Event event) {
  if (event == Ion::Events::AnalogInput) {
    return m_surfaceController.handleAnalogInput();
  }
  return FunctionApp::processEvent(event);
}

Toolbox * App::toolboxForInputEventHandler(InputEventHandler * textInput) {
  MathToolbox * toolbox = static_cast<MathToolbox *>(FunctionApp::toolboxForInputEventHandler(textInput));
  if (m_inputViewController.isDisplayingModal()) {
    // A function is being edited
    toolbox->setLibraryDelegate(this);
  }
  return toolbox;
}

bool App::didSelectInLibrary(const ToolboxMessageTree * section, const char * text) {
  ContinuousFunction::PlotType plotType;
  if (section == &EquationLibrary) {
    // The type depends on the equation, which can still be modified
    m_listController.resetPlotTypeToSet();
  } else if (LibrarySectionHasPlotType(section, &plotType)) {
    m_listController.setPlotTypeToSet(plotType);
  } else {
    return false;
  }
  /* Replace what is being edited: a whole function makes little sense inside
   * another expression, and an equation makes none. */
  m_inputViewController.setTextBody(text);
  return true;
}

bool App::isAcceptableExpression(const Expression expression) {
  if (m_inputViewController.isEditing() && !expression.isUninitialized() && expression.type() == ExpressionNode::Type::Equal) {
    return TextFieldDelegateApp::isAcceptableExpression(expression.childAtIndex(0))
      && TextFieldDelegateApp::isAcceptableExpression(expression.childAtIndex(1))
      && ExpressionCanBeSerialized(expression, false, Expression(), localContext());
  }
  return FunctionApp::isAcceptableExpression(expression);
}
#endif

CodePoint App::XNT() {
  if (m_inputViewController.isEditing()) {
#if GRAPH_SURFACES
    ContinuousFunction::PlotType plotType;
    if (m_listController.hasPlotTypeToSet(&plotType)) {
      return ContinuousFunction::SymbolForPlotType(plotType);
    }
#endif
    int selectedFunctionIndex = m_listController.selectedRow();
    Ion::Storage::Record record = functionStore()->recordAtIndex(selectedFunctionIndex);
    return functionStore()->modelForRecord(record)->symbol();
  }
  return 'x';
}

NestedMenuController * App::variableBoxForInputEventHandler(InputEventHandler * textInput) {
  MathVariableBoxController * varBox = AppsContainer::sharedAppsContainer()->variableBoxController();
  varBox->setSender(textInput);
  varBox->lockDeleteEvent(MathVariableBoxController::Page::Function);
  return varBox;
}

}

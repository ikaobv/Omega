#include "space_model_controller.h"

namespace Regression {

SpaceModelController::SpaceModelController(Responder * parentResponder, SpaceStore * store) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this),
  m_store(store)
{
}

I18n::Message SpaceModelController::ModelName(SpaceStore::Model model) {
  return model == SpaceStore::Model::Plane ? I18n::Message::Plane : I18n::Message::Quadratic;
}

const char * SpaceModelController::title() {
  return I18n::translate(I18n::Message::Regression);
}

void SpaceModelController::didBecomeFirstResponder() {
  selectCellAtLocation(0, static_cast<int>(m_store->model()));
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool SpaceModelController::handleEvent(Ion::Events::Event event) {
  bool choose = event == Ion::Events::OK || event == Ion::Events::EXE;
  if (choose) {
    m_store->setModel(static_cast<SpaceStore::Model>(selectedRow()));
  }
  if (choose || event == Ion::Events::Left) {
    static_cast<StackViewController *>(parentResponder())->pop();
    return true;
  }
  return false;
}

void SpaceModelController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  MessageTableCellWithMessage * myCell = static_cast<MessageTableCellWithMessage *>(cell);
  SpaceStore::Model model = static_cast<SpaceStore::Model>(index);
  myCell->setMessage(ModelName(model));
  myCell->setAccessoryMessage(model == SpaceStore::Model::Plane ? I18n::Message::PlaneRegressionFormula : I18n::Message::QuadraticSurfaceRegressionFormula);
}

}

#include "app.h"
#include "matrices_icon.h"
#include <apps/i18n.h>

using namespace Shared;

namespace Matrices {

I18n::Message App::Descriptor::name() {
  return I18n::Message::MatricesApp;
}

I18n::Message App::Descriptor::upperName() {
  return I18n::Message::MatricesAppCapital;
}

App::Descriptor::ExaminationLevel App::Descriptor::examinationLevel() {
  return App::Descriptor::ExaminationLevel::Strict;
}

const Image * App::Descriptor::icon() {
  return ImageStore::MatricesIcon;
}

App * App::Snapshot::unpack(Container * container) {
  return new (container->currentAppBuffer()) App(this);
}

App::Descriptor * App::Snapshot::descriptor() {
  static Descriptor descriptor;
  return &descriptor;
}

void App::Snapshot::reset() {
  m_store.reset();
  setActiveTab(0);
}

App::App(Snapshot * snapshot) :
  TextFieldDelegateApp(snapshot, &m_tabViewController),
  m_solution(),
  m_dataController(&m_dataHeader, this, snapshot->store(), &m_dataHeader),
  m_dataHeader(&m_dataStackViewController, &m_dataController, &m_dataController),
  m_dataStackViewController(&m_tabViewController, &m_dataHeader),
  m_resultController(&m_tabViewController, SolutionController::Content::Result, snapshot->store(), &m_solution),
  m_stepsController(&m_tabViewController, SolutionController::Content::Steps, snapshot->store(), &m_solution),
  m_tabViewController(&m_modalViewController, snapshot, &m_dataStackViewController, &m_resultController, &m_stepsController)
{
}

}

#include "app.h"
#include "lab_icon.h"
#include <apps/i18n.h>

namespace Lab {

I18n::Message App::Descriptor::name() {
  return I18n::Message::LabApp;
}

I18n::Message App::Descriptor::upperName() {
  return I18n::Message::LabAppCapital;
}

App::Descriptor::ExaminationLevel App::Descriptor::examinationLevel() {
  return App::Descriptor::ExaminationLevel::Strict;
}

const Image * App::Descriptor::icon() {
  return ImageStore::LabIcon;
}

App::Snapshot::Snapshot() {
  reset();
}

App * App::Snapshot::unpack(Container * container) {
  return new (container->currentAppBuffer()) App(this);
}

App::Descriptor * App::Snapshot::descriptor() {
  static Descriptor descriptor;
  return &descriptor;
}

void App::Snapshot::reset() {
  for (int i = 0; i < k_numberOfTools; i++) {
    Tools[i].applyExample(m_settings + i, 0);
  }
}

App::App(Snapshot * snapshot) :
  TextFieldDelegateApp(snapshot, &m_stackViewController),
  m_sceneController(nullptr),
  m_settingsController(nullptr, this, &m_sceneController),
  m_toolListController(nullptr, snapshot->settings(0), &m_settingsController),
  m_sectionListController(&m_stackViewController, &m_toolListController),
  m_stackViewController(&m_modalViewController, &m_sectionListController)
{
}

bool App::processEvent(Ion::Events::Event event) {
  if (event == Ion::Events::AnalogInput) {
    return m_sceneController.handleAnalogInput();
  }
  return TextFieldDelegateApp::processEvent(event);
}

}

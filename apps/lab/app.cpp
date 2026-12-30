#include "app.h"
#include "lab_icon.h"
#include <apps/i18n.h>
#include <apps/saved_session.h>
#include <algorithm>
#include <string.h>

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

#if ION_SAVED_FILES
void App::Snapshot::save(SessionText * text) {
  for (int i = 0; i < k_numberOfTools; i++) {
    const Settings * settings = m_settings + i;
    if (settings->example == 0) {
      continue;
    }
    // The numbers of settings identify the tool a little better
    text->line("lab").add(i).add(Tools[i].numberOfTexts).add(Tools[i].numberOfValues).add(settings->example);
    for (int j = 0; j < Tools[i].numberOfTexts; j++) {
      text->add(settings->texts[j]);
    }
    for (int j = 0; j < Tools[i].numberOfValues; j++) {
      text->add(static_cast<double>(settings->values[j]));
    }
  }
}

bool App::Snapshot::restore(SessionLine * line) {
  int tool, n, example;
  if (!line->is("lab") || !line->read(&tool, 0, k_numberOfTools - 1)) {
    return false;
  }
  const ToolDescription * description = Tools + tool;
  if (!line->read(&n, description->numberOfTexts, description->numberOfTexts) || !line->read(&n, description->numberOfValues, description->numberOfValues)
   || !line->read(&example, Settings::k_noExample, description->numberOfExamples - 1)) {
    return false;
  }
  Settings settings = m_settings[tool];
  for (int j = 0; j < description->numberOfTexts; j++) {
    const char * text = line->readText();
    if (text == nullptr || strlen(text) >= Settings::k_textSize) {
      return false;
    }
    strlcpy(settings.texts[j], text, Settings::k_textSize);
  }
  for (int j = 0; j < description->numberOfValues; j++) {
    const ValueDescription & value = description->values[j];
    double d;
    if (!line->read(&d)) {
      return false;
    }
    d = std::max<double>(value.minimum, std::min<double>(d, value.maximum));
    settings.values[j] = value.isChoice() ? static_cast<int>(d) : d;
  }
  settings.example = example;
  m_settings[tool] = settings;
  return true;
}
#endif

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

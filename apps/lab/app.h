#ifndef LAB_APP_H
#define LAB_APP_H

#include "menu_controller.h"
#include "scene_controller.h"
#include "settings_controller.h"
#include "../shared/shared_app.h"
#include "../shared/text_field_delegate_app.h"
#include <escher.h>

namespace Lab {

/* An application to explore vector fields, dynamical systems and topology. The
 * user chooses a section, then a tool, then its settings, and at last sees the
 * scene. */

class App : public Shared::TextFieldDelegateApp {
public:
  class Descriptor : public ::App::Descriptor {
  public:
    I18n::Message name() override;
    I18n::Message upperName() override;
    App::Descriptor::ExaminationLevel examinationLevel() override;
    const Image * icon() override;
  };
  class Snapshot : public ::SharedApp::Snapshot {
  public:
    Snapshot();
    App * unpack(Container * container) override;
    void reset() override;
#if ION_SAVED_FILES
    void save(SessionText * text) override;
    bool restore(SessionLine * line) override;
#endif
    Descriptor * descriptor() override;
    Settings * settings(int tool) { return m_settings + tool; }
  private:
    Settings m_settings[k_numberOfTools];
  };
  static App * app() { return static_cast<App *>(Container::activeApp()); }
  TELEMETRY_ID("Lab");
  // The variable key gives the variable of the formula being edited
  CodePoint XNT() override { return m_settingsController.variable(); }
  bool XNTCanBeOverriden() const override { return false; }
  int numberOfTimers() override { return m_sceneController.needsTimer(); }
  Timer * timerAtIndex(int i) override { return m_sceneController.timer(); }
  bool processEvent(Ion::Events::Event event) override;
private:
  App(Snapshot * snapshot);
  SceneController m_sceneController;
  SettingsController m_settingsController;
  ToolListController m_toolListController;
  SectionListController m_sectionListController;
  StackViewController m_stackViewController;
};

}

#endif

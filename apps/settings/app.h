#ifndef SETTINGS_APP_H
#define SETTINGS_APP_H

#include "main_controller.h"
#include "../shared/text_field_delegate_app.h"

namespace Settings {

class App : public Shared::TextFieldDelegateApp {
public:
  class Descriptor : public ::App::Descriptor {
  public:
    I18n::Message name() override;
    I18n::Message upperName() override;
    App::Descriptor::ExaminationLevel examinationLevel() override;
    const Image * icon() override;
  };
  class Snapshot : public ::App::Snapshot {
  public:
    Snapshot() : m_isChangingDarkMode(false) {}
    App * unpack(Container * container) override;
    Descriptor * descriptor() override;
    // The app is about to be opened again, on the same row
    void willChangeDarkMode() { m_isChangingDarkMode = true; }
    bool didChangeDarkMode() {
      bool result = m_isChangingDarkMode;
      m_isChangingDarkMode = false;
      return result;
    }
  private:
    bool m_isChangingDarkMode;
  };
  TELEMETRY_ID("Settings");
private:
  App(Snapshot * snapshot);
  MainController m_mainController;
  StackViewController m_stackViewController;
};

}

#endif

#ifndef APPS_SCRIPT_FILES_TIMER_H
#define APPS_SCRIPT_FILES_TIMER_H

#if ION_SCRIPT_FILES

#include <escher.h>

class AppsContainer;

class ScriptFilesTimer : public Timer {
public:
  ScriptFilesTimer(AppsContainer * container);
private:
  bool fire() override;
  AppsContainer * m_container;
  bool m_hasWarned;
};

#endif

#endif

#ifndef APPS_SAVED_FILES_TIMER_H
#define APPS_SAVED_FILES_TIMER_H

#if ION_SAVED_FILES

#include <escher.h>

class AppsContainer;

class SavedFilesTimer : public Timer {
public:
  SavedFilesTimer(AppsContainer * container);
private:
  bool fire() override;
  AppsContainer * m_container;
  bool m_hasWarned;
};

#endif

#endif

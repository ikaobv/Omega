#include "saved_files_timer.h"

#if ION_SAVED_FILES

#include "apps_container.h"
#include "saved_session.h"
#include <apps/code/script_files.h>

SavedFilesTimer::SavedFilesTimer(AppsContainer * container) :
  Timer(1000 / Timer::TickDuration),
  m_container(container),
  m_hasWarned(false)
{
}

bool SavedFilesTimer::fire() {
  m_container->resumeSavingIfNeeded();
  // Save the session even if the scripts couldn't be
  bool success = Code::ScriptFiles::sharedScriptFiles()->saveIfNeeded();
  success = SavedSession::sharedSavedSession()->saveIfNeeded() && success;
  if (success) {
    m_hasWarned = false;
    return false;
  }
  if (m_hasWarned) {
    return false;
  }
  m_hasWarned = true;
  m_container->dataWasNotSaved();
  return true;
}

#endif

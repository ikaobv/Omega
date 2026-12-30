#include "script_files_timer.h"

#if ION_SCRIPT_FILES

#include "apps_container.h"
#include <apps/code/script_files.h>

ScriptFilesTimer::ScriptFilesTimer(AppsContainer * container) :
  Timer(1000 / Timer::TickDuration),
  m_container(container),
  m_hasWarned(false)
{
}

bool ScriptFilesTimer::fire() {
  if (Code::ScriptFiles::sharedScriptFiles()->saveIfNeeded()) {
    m_hasWarned = false;
    return false;
  }
  if (m_hasWarned) {
    return false;
  }
  m_hasWarned = true;
  m_container->scriptsWereNotSaved();
  return true;
}

#endif

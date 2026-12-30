#ifndef APPS_SAVED_SESSION_H
#define APPS_SAVED_SESSION_H

#if ION_SAVED_FILES

#include "saved_files.h"
#include <ion/storage.h>

class AppsContainer;

namespace Shared {
class DoublePairStore;
class Interval;
}

/* The functions, the variables, the tables and the settings, in a text file.
 * Copying the storage as it is wouldn't work: the expressions contain
 * addresses that change with each version of the application.
 *
 * Each line is a key followed by fields, separated by tabulations. The lines
 * that can't be restored, for instance because the storage is full, are kept
 * in the file. */

class SessionText {
public:
  SessionText & line(const char * key);
  SessionText & add(const char * text);
  SessionText & add(int i);
  SessionText & add(double d); // Without any loss
  const std::string & text() const { return m_text; }
  // The same line for all the apps with series of pairs
  void addSeries(const char * key, const Shared::DoublePairStore * store, int series);
  void addInterval(const char * key, int index, Shared::Interval * interval);
private:
  std::string m_text;
};

class SessionLine {
public:
  SessionLine(const std::string & line);
  bool is(const char * key) const { return m_fields[0] == key; }
  // The next field. These return false or nullptr if it is missing or wrong.
  const char * readText();
  bool read(int * i, int min, int max);
  bool read(double * d, bool finite = true);
  bool readSeries(Shared::DoublePairStore * store, int series);
  bool readInterval(Shared::Interval * interval);
private:
  std::vector<std::string> m_fields;
  size_t m_next;
};

class SavedSession {
public:
  static SavedSession * sharedSavedSession();
  // No app can be active
  void load(AppsContainer * container);
  // Returns false if something couldn't be saved
  bool save();
  // To be called regularly
  bool saveIfNeeded() { return m_isPaused || m_container == nullptr || !m_tracker.shouldSaveNow(checksum()) || save(); }
  void setPaused(bool paused) { m_isPaused = paused; }
private:
  SavedSession() : m_container(nullptr), m_systemLanguage(0), m_isPaused(false), m_lastSaveFailed(false), m_mustKeepFile(false) {}
  uint32_t checksum() const;
  void saveSettings(SessionText * text) const;
  bool restoreSetting(SessionLine * line) const;
  bool restore(const std::string & line);
  AppsContainer * m_container;
  std::vector<std::string> m_otherLines;
  int m_systemLanguage;
  bool m_isPaused;
  bool m_lastSaveFailed;
  bool m_mustKeepFile;
  SavedFiles::ChangeTracker m_tracker;
};

#endif

#endif

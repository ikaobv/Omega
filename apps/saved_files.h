#ifndef APPS_SAVED_FILES_H
#define APPS_SAVED_FILES_H

#if ION_SAVED_FILES

#include <stdint.h>
#include <string>
#include <vector>

/* Files that outlive the application, in ION_SAVED_FILES_DIRECTORY. Losing
 * power while one is written doesn't damage its previous version. */

namespace SavedFiles {

// The path of a file or of a directory, such as "scripts". "" for the root.
std::string PathOf(const std::string & name);
bool Exists(const std::string & path);
void CreateDirectories(const std::string & path);
bool Read(const std::string & path, size_t maxSize, std::string * result);
bool Write(const std::string & path, const std::string & text);
std::vector<std::string> FileNames(const std::string & directory);
// Finish the writes that were interrupted. To be called before reading.
void RecoverTemporaryFiles(const std::string & directory);

// 0 if there is no valid character. Text read from files must be checked.
size_t LengthOfUTF8Character(const std::string & text, size_t i);

/* Decides when to save, from a checksum of the data. */

class ChangeTracker {
public:
  ChangeTracker() : m_saved(0), m_last(0), m_numberOfPostponements(0) {}
  // To be called regularly. Waits until the changes pause, but not for long.
  bool shouldSaveNow(uint32_t checksum);
  bool hasChanged(uint32_t checksum) const { return checksum != m_saved; }
  void didSave(uint32_t checksum);
private:
  static constexpr int k_maxNumberOfPostponements = 5;
  uint32_t m_saved;
  uint32_t m_last;
  int m_numberOfPostponements;
};

}

#endif

#endif

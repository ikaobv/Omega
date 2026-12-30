#ifndef CODE_SCRIPT_FILES_H
#define CODE_SCRIPT_FILES_H

#if ION_SCRIPT_FILES

#include <stdint.h>
#include <string>
#include <vector>

namespace Code {

/* Keeps a copy of the Python scripts in ION_SCRIPT_FILES_DIRECTORY, one plain
 * .py file each, because the storage is lost when the application is closed.
 *
 * k_indexName lists the scripts in their order, each one after a 0 or a 1, its
 * auto importation status. Once it exists, the default scripts are no longer
 * added, so that they can be deleted.
 *
 * A file is only deleted when its script was loaded or saved by this session
 * and is no longer in the storage. The files that couldn't be loaded, for
 * instance because the storage is full, are left as they are. */

class ScriptFiles {
public:
  static ScriptFiles * sharedScriptFiles();
  // Returns false if no scripts have ever been saved
  bool load();
  /* Writes what has changed. Returns false if something couldn't be saved. It
   * can be called while a script is being edited. */
  bool save();
  // To be called regularly. Saves once the changes pause. Same result as save.
  bool saveIfNeeded();
  /* In exam mode the storage is emptied, but not the files. Leaving it brings
   * the scripts back. */
  void setPaused(bool paused);
private:
  static constexpr int k_maxPostponements = 5;
  struct File {
    std::string name;
    uint32_t checksum; // Of the content
    bool autoImportation;
  };
  ScriptFiles() : m_isPaused(false), m_hasIndex(false), m_lastSaveFailed(false), m_lastChecksum(0), m_savedChecksum(0), m_numberOfPostponements(0) {}
  static uint32_t StorageChecksum();
  bool loadFile(const char * name, bool autoImportation);
  bool writeIndex(const std::vector<File> & files);
  // The scripts whose file has the same content as the storage, or an older one
  std::vector<File> m_files;
  bool m_isPaused;
  bool m_hasIndex;
  bool m_lastSaveFailed;
  uint32_t m_lastChecksum;
  uint32_t m_savedChecksum;
  int m_numberOfPostponements;
};

}

#endif

#endif

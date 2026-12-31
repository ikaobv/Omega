#include "script_files.h"

#if ION_SAVED_FILES

#include "script.h"
#include "script_store.h"
#include <ion/keyboard_recorder.h>
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <strings.h>

using namespace SavedFiles;

namespace Code {

static constexpr const char * k_indexName = "index.txt";
static constexpr const char * k_backupExtension = ".old";

static std::string Directory() {
  return SavedFiles::PathOf("scripts");
}

static std::string ScriptPath(const std::string & name) {
  return Directory() + "/" + name;
}

/* Names that are safe on the SD card and that Python can import. The scripts
 * renamed with the os module can have others. */
static bool IsValidName(const char * name) {
  size_t length = strlen(name);
  constexpr size_t k_extensionLength = 1 + ScriptStore::k_scriptExtensionLength;
  if (length <= k_extensionLength || length > 100 || strcmp(name + length - k_extensionLength, ".py") != 0) {
    return false;
  }
  for (size_t i = 0; i < length - k_extensionLength; i++) {
    char c = name[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) {
      return false;
    }
  }
  return true;
}

/* The files can come from a computer: remove what the editor can't show. The
 * rest of the application requires a valid UTF-8 text. */
static std::string CleanText(const std::string & text) {
  std::string result;
  size_t i = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
  while (i < text.size()) {
    size_t length = LengthOfUTF8Character(text, i);
    unsigned char c = text[i];
    if (length == 0) {
      result += '?';
      length = 1;
    } else if (c == '\t') {
      result += "  "; // As many spaces as TextArea::k_indentationSpaces
    } else if (length > 1 || (c >= 0x20 && c != 0x7F) || c == '\n') {
      result.append(text, i, length);
    }
    i += length;
  }
  return result;
}

static uint32_t Checksum(const std::string & text) {
  return Ion::crc32Byte(reinterpret_cast<const uint8_t *>(text.data()), text.size());
}

/* While a script is being edited, its record also holds all the free space of
 * the storage: stop at the null character. There may be none if another kind
 * of record was renamed with the os module. */
static std::string TextOf(const Script & script) {
  Ion::Storage::Record::Data data = script.value();
  if (data.size <= Script::StatusSize()) {
    return std::string();
  }
  const char * text = static_cast<const char *>(data.buffer) + Script::StatusSize();
  return std::string(text, strnlen(text, data.size - Script::StatusSize()));
}

static bool AutoImportationStatusOf(const Script & script) {
  return script.value().size >= Script::StatusSize() && script.autoImportationStatus();
}

static Script ScriptAtIndex(int index) {
  return Script(Ion::Storage::sharedStorage()->recordWithExtensionAtIndex(ScriptStore::k_scriptExtension, index));
}

ScriptFiles * ScriptFiles::sharedScriptFiles() {
  static ScriptFiles scriptFiles;
  return &scriptFiles;
}

bool ScriptFiles::loadFile(const char * name, bool autoImportation) {
  Ion::Storage * storage = Ion::Storage::sharedStorage();
  std::string text;
  if (!IsValidName(name) || !storage->recordNamed(name).isNull() || !Read(ScriptPath(name), Ion::Storage::k_storageSize, &text)) {
    return false;
  }
  text = CleanText(text);
  std::string record = std::string(1, static_cast<char>(autoImportation)) + text;
  size_t size = record.size() + 1;
  // Check the room, because the storage would display a message
  if (sizeof(Ion::Storage::record_size_t) + strlen(name) + 1 + size > storage->availableSize()
   || storage->createRecordWithFullName(name, record.c_str(), size) != Ion::Storage::Record::ErrorStatus::None) {
    return false;
  }
  m_files.push_back({name, Checksum(text), autoImportation});
  return true;
}

bool ScriptFiles::load() {
  m_files.clear();
  RecoverTemporaryFiles(Directory());
  std::string index;
  m_hasIndex = Read(ScriptPath(k_indexName), 2 * Ion::Storage::k_storageSize, &index);
  size_t i = 0;
  while (i < index.size()) {
    size_t end = std::min(index.find('\n', i), index.size());
    std::string line = index.substr(i, end - i);
    if (line.size() > 2 && line[1] == ' ') {
      loadFile(line.c_str() + 2, line[0] == '1');
    }
    i = end + 1;
  }
  // The files that were copied to the SD card
  for (const std::string & name : FileNames(Directory())) {
    loadFile(name.c_str(), true);
  }
  uint32_t checksum = StorageChecksum();
  // There may be other scripts already, created in exam mode
  bool isComplete = static_cast<int>(m_files.size()) == Ion::Storage::sharedStorage()->numberOfRecordsWithExtension(ScriptStore::k_scriptExtension);
  m_tracker.didSave(m_hasIndex && isComplete ? checksum : ~checksum);
  m_lastSaveFailed = false;
  return m_hasIndex;
}

bool ScriptFiles::writeIndex(const std::vector<File> & files) {
  std::string index;
  for (const File & file : files) {
    index += file.autoImportation ? "1 " : "0 ";
    index += file.name + "\n";
  }
  return Write(ScriptPath(k_indexName), index);
}

uint32_t ScriptFiles::StorageChecksum() {
  uint32_t checksums[2] = {0, 0};
  int numberOfScripts = Ion::Storage::sharedStorage()->numberOfRecordsWithExtension(ScriptStore::k_scriptExtension);
  for (int i = 0; i < numberOfScripts; i++) {
    Script script = ScriptAtIndex(i);
    uint32_t values[4] = {checksums[0], Checksum(std::string(script.fullName())), Checksum(TextOf(script)), AutoImportationStatusOf(script)};
    checksums[0] = Ion::crc32Word(values, 4);
  }
  checksums[1] = numberOfScripts;
  return Ion::crc32Word(checksums, 2);
}

bool ScriptFiles::save() {
  if (m_isPaused) {
    return true;
  }
  uint32_t checksum = StorageChecksum();
  if (!m_lastSaveFailed && !m_tracker.hasChanged(checksum)) {
    return true;
  }
  Ion::Keyboard::Recorder recorder; // Writing takes a while
  CreateDirectories(Directory());

  bool success = true;
  std::vector<File> files;
  int numberOfScripts = Ion::Storage::sharedStorage()->numberOfRecordsWithExtension(ScriptStore::k_scriptExtension);
  for (int i = 0; i < numberOfScripts; i++) {
    Script script = ScriptAtIndex(i);
    std::string name = script.fullName();
    if (name[0] == Ion::Storage::k_dotChar) {
      // A new script that is being named
      continue;
    }
    // The SD card doesn't distinguish "A.py" and "a.py"
    bool isValid = IsValidName(name.c_str()) && std::none_of(files.begin(), files.end(), [&name](const File & file) { return strcasecmp(file.name.c_str(), name.c_str()) == 0; });
    if (!isValid) {
      success = false;
      continue;
    }
    std::string text = TextOf(script);
    File file = {name, Checksum(text), AutoImportationStatusOf(script)};
    auto previous = std::find_if(m_files.begin(), m_files.end(), [&name](const File & f) { return f.name == name; });
    if (previous == m_files.end() || previous->checksum != file.checksum) {
      std::string path = ScriptPath(name);
      bool isKnown = std::any_of(m_files.begin(), m_files.end(), [&name](const File & f) { return strcasecmp(f.name.c_str(), name.c_str()) == 0; });
      if (!isKnown && Exists(path)) {
        // This file wasn't loaded: keep it
        remove((path + k_backupExtension).c_str());
        rename(path.c_str(), (path + k_backupExtension).c_str());
      }
      if (!Write(path, text)) {
        success = false;
        if (previous != m_files.end()) {
          files.push_back(*previous);
        }
        continue;
      }
    }
    files.push_back(file);
  }

  /* Delete last, and only if the rest is safe: the script may have been
   * renamed. */
  for (const File & file : m_files) {
    if (std::any_of(files.begin(), files.end(), [&file](const File & f) { return strcasecmp(f.name.c_str(), file.name.c_str()) == 0; })) {
      continue;
    }
    std::string path = ScriptPath(file.name);
    if (!success || (remove(path.c_str()) != 0 && Exists(path))) {
      success = false;
      files.push_back(file);
    }
  }

  success = writeIndex(files) && success;
  m_hasIndex = m_hasIndex || success;
  m_files = files;
  m_lastSaveFailed = !success;
  m_tracker.didSave(checksum);
  return success;
}

bool ScriptFiles::saveIfNeeded() {
  // Failed saves are tried again at the next change, or when leaving
  return m_isPaused || !m_tracker.shouldSaveNow(StorageChecksum()) || save();
}

}

#endif

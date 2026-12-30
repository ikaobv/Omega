#include "script_files.h"

#if ION_SCRIPT_FILES

#include "script.h"
#include "script_store.h"
#include <algorithm>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

namespace Code {

static constexpr const char * k_indexName = "index.txt";
static constexpr const char * k_temporaryExtension = ".tmp";
static constexpr const char * k_backupExtension = ".old";

static std::string PathOf(const std::string & name) {
  return std::string(ION_SCRIPT_FILES_DIRECTORY "/") + name;
}

static bool Exists(const std::string & path) {
  struct stat status;
  return stat(path.c_str(), &status) == 0;
}

static void CreateDirectories() {
  // The first component can be a device, such as "sdmc:"
  std::string path = ION_SCRIPT_FILES_DIRECTORY;
  for (size_t i = path.find('/', 1); i != std::string::npos; i = path.find('/', i + 1)) {
    mkdir(path.substr(0, i).c_str(), 0777);
  }
  mkdir(path.c_str(), 0777);
}

static bool Read(const std::string & path, size_t maxSize, std::string * result) {
  FILE * file = fopen(path.c_str(), "rb");
  if (file == nullptr) {
    return false;
  }
  result->clear();
  char buffer[1024];
  size_t length;
  while (result->size() <= maxSize && (length = fread(buffer, 1, sizeof(buffer), file)) > 0) {
    result->append(buffer, length);
  }
  bool success = ferror(file) == 0 && result->size() <= maxSize;
  fclose(file);
  return success;
}

/* Losing power while writing must not damage the previous version: write
 * another file, and only then replace the first one. The SD card of the 3DS
 * can't rename over an existing file. See RecoverTemporaryFiles. */
static bool Write(const std::string & path, const std::string & text) {
  std::string temporaryPath = path + k_temporaryExtension;
  FILE * file = fopen(temporaryPath.c_str(), "wb");
  if (file == nullptr) {
    return false;
  }
  bool success = fwrite(text.data(), 1, text.size(), file) == text.size();
  success = fclose(file) == 0 && success;
  if (!success) {
    remove(temporaryPath.c_str());
    return false;
  }
  remove(path.c_str());
  return rename(temporaryPath.c_str(), path.c_str()) == 0;
}

static bool EndsWith(const std::string & text, const char * end) {
  size_t length = strlen(end);
  return text.size() > length && text.compare(text.size() - length, length, end) == 0;
}

static std::vector<std::string> FileNames() {
  std::vector<std::string> names;
  DIR * directory = opendir(ION_SCRIPT_FILES_DIRECTORY);
  if (directory == nullptr) {
    return names;
  }
  while (struct dirent * entry = readdir(directory)) {
    names.push_back(entry->d_name);
  }
  closedir(directory);
  std::sort(names.begin(), names.end());
  return names;
}

static void RecoverTemporaryFiles() {
  for (const std::string & name : FileNames()) {
    if (!EndsWith(name, k_temporaryExtension)) {
      continue;
    }
    std::string temporaryPath = PathOf(name);
    std::string path = temporaryPath.substr(0, temporaryPath.size() - strlen(k_temporaryExtension));
    if (Exists(path)) {
      // It may be incomplete
      remove(temporaryPath.c_str());
    } else {
      rename(temporaryPath.c_str(), path.c_str());
    }
  }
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

static size_t LengthOfUTF8Character(const std::string & text, size_t i) {
  unsigned char c = text[i];
  size_t length = c < 0x80 ? 1 : (c >= 0xC2 && c < 0xE0 ? 2 : (c >= 0xE0 && c < 0xF0 ? 3 : (c >= 0xF0 && c < 0xF5 ? 4 : 0)));
  for (size_t k = 1; k < length; k++) {
    if (i + k >= text.size() || (text[i + k] & 0xC0) != 0x80) {
      return 0;
    }
  }
  return length;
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
  if (!IsValidName(name) || !storage->recordNamed(name).isNull() || !Read(PathOf(name), Ion::Storage::k_storageSize, &text)) {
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
  RecoverTemporaryFiles();
  std::string index;
  m_hasIndex = Read(PathOf(k_indexName), 2 * Ion::Storage::k_storageSize, &index);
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
  for (const std::string & name : FileNames()) {
    loadFile(name.c_str(), true);
  }
  m_lastChecksum = StorageChecksum();
  // There may be other scripts already, created in exam mode
  bool isComplete = static_cast<int>(m_files.size()) == Ion::Storage::sharedStorage()->numberOfRecordsWithExtension(ScriptStore::k_scriptExtension);
  m_savedChecksum = isComplete ? m_lastChecksum : ~m_lastChecksum;
  m_lastSaveFailed = false;
  return m_hasIndex;
}

bool ScriptFiles::writeIndex(const std::vector<File> & files) {
  std::string index;
  for (const File & file : files) {
    index += file.autoImportation ? "1 " : "0 ";
    index += file.name + "\n";
  }
  return Write(PathOf(k_indexName), index);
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
  m_lastChecksum = checksum;
  m_numberOfPostponements = 0;
  if (m_hasIndex && !m_lastSaveFailed && checksum == m_savedChecksum) {
    return true;
  }
  CreateDirectories();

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
      std::string path = PathOf(name);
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
    std::string path = PathOf(file.name);
    if (!success || (remove(path.c_str()) != 0 && Exists(path))) {
      success = false;
      files.push_back(file);
    }
  }

  success = writeIndex(files) && success;
  m_hasIndex = m_hasIndex || success;
  m_files = files;
  m_lastSaveFailed = !success;
  m_savedChecksum = checksum;
  return success;
}

bool ScriptFiles::saveIfNeeded() {
  if (m_isPaused) {
    return true;
  }
  uint32_t checksum = StorageChecksum();
  if ((m_hasIndex || m_lastSaveFailed) && checksum == m_savedChecksum) {
    // Failed saves are tried again at the next change, or when leaving
    return true;
  }
  if (checksum != m_lastChecksum && m_numberOfPostponements < k_maxPostponements) {
    m_lastChecksum = checksum;
    m_numberOfPostponements++;
    return true;
  }
  return save();
}

void ScriptFiles::setPaused(bool paused) {
  if (m_isPaused == paused) {
    return;
  }
  m_isPaused = paused;
  if (!paused) {
    load();
  }
}

}

#endif

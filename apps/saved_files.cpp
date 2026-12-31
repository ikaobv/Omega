#include "saved_files.h"

#if ION_SAVED_FILES

#include <algorithm>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

namespace SavedFiles {

static constexpr const char * k_temporaryExtension = ".tmp";

std::string PathOf(const std::string & name) {
  std::string directory = ION_SAVED_FILES_DIRECTORY;
  return name.empty() ? directory : directory + "/" + name;
}

bool Exists(const std::string & path) {
  struct stat status;
  return stat(path.c_str(), &status) == 0;
}

void CreateDirectories(const std::string & path) {
  // The first component can be a device, such as "sdmc:"
  for (size_t i = path.find('/', 1); i != std::string::npos; i = path.find('/', i + 1)) {
    mkdir(path.substr(0, i).c_str(), 0777);
  }
  mkdir(path.c_str(), 0777);
}

bool Read(const std::string & path, size_t maxSize, std::string * result) {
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
bool Write(const std::string & path, const std::string & text) {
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

std::vector<std::string> FileNames(const std::string & path) {
  std::vector<std::string> names;
  DIR * directory = opendir(path.c_str());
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

void RecoverTemporaryFiles(const std::string & directory) {
  for (const std::string & name : FileNames(directory)) {
    if (!EndsWith(name, k_temporaryExtension)) {
      continue;
    }
    std::string temporaryPath = directory + "/" + name;
    std::string path = temporaryPath.substr(0, temporaryPath.size() - strlen(k_temporaryExtension));
    if (Exists(path)) {
      // It may be incomplete
      remove(temporaryPath.c_str());
    } else {
      rename(temporaryPath.c_str(), path.c_str());
    }
  }
}

size_t LengthOfUTF8Character(const std::string & text, size_t i) {
  unsigned char c = text[i];
  size_t length = c < 0x80 ? 1 : (c >= 0xC2 && c < 0xE0 ? 2 : (c >= 0xE0 && c < 0xF0 ? 3 : (c >= 0xF0 && c < 0xF5 ? 4 : 0)));
  for (size_t k = 1; k < length; k++) {
    if (i + k >= text.size() || (text[i + k] & 0xC0) != 0x80) {
      return 0;
    }
  }
  return length;
}

bool ChangeTracker::shouldSaveNow(uint32_t checksum) {
  if (!hasChanged(checksum)) {
    m_numberOfPostponements = 0;
    return false;
  }
  if (checksum != m_last && m_numberOfPostponements < k_maxNumberOfPostponements) {
    m_last = checksum;
    m_numberOfPostponements++;
    return false;
  }
  return true;
}

void ChangeTracker::didSave(uint32_t checksum) {
  m_saved = checksum;
  m_last = checksum;
  m_numberOfPostponements = 0;
}

}

#endif

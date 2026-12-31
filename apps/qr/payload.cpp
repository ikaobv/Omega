#include "payload.h"
#include <algorithm>
#include <assert.h>
#include <string.h>

namespace QR {

constexpr size_t Payload::k_maxSize;
constexpr size_t Payload::k_maxNameSize;

uint32_t Payload::CRC32(const char * data, size_t length) {
  // Ion::crc32Byte is another variant, that browsers would have to imitate
  uint32_t crc = 0xFFFFFFFF;
  for (size_t i = 0; i < length; i++) {
    crc ^= static_cast<uint8_t>(data[i]);
    for (int bit = 0; bit < 8; bit++) {
      crc = (crc >> 1) ^ (crc & 1 ? 0xEDB88320 : 0);
    }
  }
  return ~crc;
}

static bool readHexadecimal(const char * text, int numberOfDigits, uint32_t * result) {
  *result = 0;
  for (int i = 0; i < numberOfDigits; i++) {
    char c = text[i];
    int digit = c >= '0' && c <= '9' ? c - '0' : (c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1);
    if (digit < 0) {
      return false;
    }
    *result = 16 * *result + digit;
  }
  return true;
}

void Payload::reset() {
  m_buffer[0] = 0;
  m_name[0] = 0;
  memset(m_lengths, 0, sizeof(m_lengths));
  m_length = 0;
  m_partSize = 0;
  m_textOffset = 0;
  m_crc = 0;
  m_numberOfParts = 0;
  m_numberOfReadParts = 0;
  m_type = Type::None;
}

Payload::Status Payload::add(const char * code, size_t length) {
  uint32_t crc, part, numberOfParts;
  bool hasHeader = length > k_headerSize
    && memcmp(code, "DI1", 3) == 0
    && (code[3] == 'L' || code[3] == 'P' || code[3] == 'D')
    && readHexadecimal(code + 4, 8, &crc)
    && readHexadecimal(code + 12, 2, &part)
    && readHexadecimal(code + 14, 2, &numberOfParts)
    && part < numberOfParts;

  if (!hasHeader) {
    if (length == 0) {
      return Status::AlreadyKnown;
    }
    reset();
    if (length > k_maxSize) {
      return Status::TooLong;
    }
    memcpy(m_buffer, code, length);
    m_length = length;
    m_numberOfParts = 1;
    m_numberOfReadParts = 1;
    m_lengths[0] = 1;
    /* A guess. The commands of LaTeX and the math mode have no meaning in
     * Python, where a "\" is only found in strings and at the end of lines. */
    m_buffer[length] = 0;
    bool looksLikePython = strstr(m_buffer, "print(") || strstr(m_buffer, "import ") || strstr(m_buffer, "def ") || strchr(m_buffer, '#') || strstr(m_buffer, "**");
    const char * lineFeed = strchr(m_buffer, '\n');
    bool looksLikeLatex = strchr(m_buffer, '\\') || strchr(m_buffer, '$') || strchr(m_buffer, '^') || lineFeed == nullptr;
    m_type = m_expectedType != Type::None ? m_expectedType : (looksLikePython || !looksLikeLatex ? Type::Python : Type::Latex);
    cleanText();
    return m_length == 0 ? Status::Corrupted : Status::Complete;
  }

  Type type = code[3] == 'L' ? Type::Latex : (code[3] == 'P' ? Type::Python : Type::Data);
  if (m_numberOfParts != static_cast<int>(numberOfParts) || m_crc != crc || m_type != type) {
    // Something else is being imported from now on
    reset();
    m_type = type;
    m_crc = crc;
    m_numberOfParts = numberOfParts;
  }
  if (m_lengths[part] != 0) {
    return Status::AlreadyKnown;
  }
  size_t partLength = length - k_headerSize;
  bool isLast = part == numberOfParts - 1;
  if (!isLast) {
    if (m_partSize != 0 && m_partSize != partLength) {
      reset();
      return Status::Corrupted;
    }
    if (m_partSize == 0) {
      m_partSize = partLength;
      if (m_lengths[numberOfParts - 1] != 0) {
        // The last part was waiting at the end of the buffer
        size_t lastLength = m_lengths[numberOfParts - 1];
        if (m_partSize * (numberOfParts - 1) + lastLength > k_maxSize) {
          reset();
          return Status::TooLong;
        }
        memmove(m_buffer + m_partSize * (numberOfParts - 1), m_buffer + k_maxSize - lastLength, lastLength);
      }
    }
  }
  size_t offset = isLast && m_partSize == 0 && numberOfParts > 1 ? k_maxSize - std::min(partLength, k_maxSize) : m_partSize * part;
  if (partLength > k_maxSize || offset + partLength > k_maxSize) {
    reset();
    return Status::TooLong;
  }
  memcpy(m_buffer + offset, code + k_headerSize, partLength);
  m_lengths[part] = partLength;
  m_numberOfReadParts++;
  return m_numberOfReadParts == m_numberOfParts ? finish() : Status::NewPart;
}

Payload::Status Payload::finish() {
  m_length = m_partSize * (m_numberOfParts - 1) + m_lengths[m_numberOfParts - 1];
  m_buffer[m_length] = 0;
  if (CRC32(m_buffer, m_length) != m_crc) {
    reset();
    return Status::Corrupted;
  }
  if (m_type == Type::Python) {
    const char * lineFeed = static_cast<const char *>(memchr(m_buffer, '\n', m_length));
    if (lineFeed != nullptr) {
      setName(m_buffer, lineFeed - m_buffer);
      m_textOffset = lineFeed + 1 - m_buffer;
    }
  }
  cleanText();
  return Status::Complete;
}

static bool IsUTF8(const char * text, size_t length) {
  size_t i = 0;
  while (i < length) {
    unsigned char c = text[i++];
    int numberOfFollowingBytes = c < 0x80 ? 0 : (c >= 0xC2 && c < 0xE0 ? 1 : (c >= 0xE0 && c < 0xF0 ? 2 : (c >= 0xF0 && c < 0xF5 ? 3 : -1)));
    if (numberOfFollowingBytes < 0) {
      return false;
    }
    for (int k = 0; k < numberOfFollowingBytes; k++) {
      if (i >= length || (text[i++] & 0xC0) != 0x80) {
        return false;
      }
    }
  }
  return true;
}

void Payload::decodeLatin1() {
  /* The text of a QR code is in ISO 8859-1 when it isn't in UTF-8. Decoding
   * UTF-8 in the rest of the app requires a valid text. */
  if (IsUTF8(m_buffer + m_textOffset, m_length - m_textOffset)) {
    return;
  }
  size_t numberOfLongCharacters = 0;
  for (size_t i = m_textOffset; i < m_length; i++) {
    numberOfLongCharacters += static_cast<unsigned char>(m_buffer[i]) >= 0xA0;
  }
  bool canExpand = m_length + numberOfLongCharacters <= k_maxSize;
  size_t i = m_length;
  size_t j = canExpand ? m_length + numberOfLongCharacters : m_length;
  m_length = j;
  m_buffer[m_length] = 0;
  // Backwards, because the text gets longer
  while (i > m_textOffset) {
    unsigned char c = m_buffer[--i];
    if (c >= 0xA0 && canExpand) {
      m_buffer[--j] = 0x80 | (c & 0x3F);
      m_buffer[--j] = 0xC0 | (c >> 6);
    } else {
      m_buffer[--j] = c < 0x80 ? c : '?';
    }
  }
}

void Payload::cleanText() {
  decodeLatin1();
  /* Remove the characters that the editor can't show, and null characters
   * because the text ends with one. Tabulations become as many spaces as the
   * editor uses, when there is enough room. */
  constexpr size_t k_spacesPerTabulation = 2;
  size_t j = m_textOffset;
  size_t numberOfTabulations = 0;
  for (size_t i = m_textOffset; i < m_length; i++) {
    char c = m_buffer[i];
    if (static_cast<unsigned char>(c) >= 0x20 || c == '\n' || c == '\t') {
      numberOfTabulations += c == '\t';
      m_buffer[j++] = c;
    }
  }
  bool canExpand = j + (k_spacesPerTabulation - 1) * numberOfTabulations <= k_maxSize;
  m_length = canExpand ? j + (k_spacesPerTabulation - 1) * numberOfTabulations : j;
  m_buffer[m_length] = 0;
  // Backwards, because the text gets longer
  size_t k = m_length;
  while (j > m_textOffset) {
    char c = m_buffer[--j];
    if (c != '\t') {
      m_buffer[--k] = c;
    } else {
      for (size_t n = 0; n < (canExpand ? k_spacesPerTabulation : 1); n++) {
        m_buffer[--k] = ' ';
      }
    }
  }
}

void Payload::setName(const char * name, size_t length) {
  // See Code::Script::nameCompliant
  size_t j = 0;
  for (size_t i = 0; i < length && name[i] != '.' && j < k_maxNameSize - 1; i++) {
    char c = name[i];
    if (c >= 'A' && c <= 'Z') {
      c += 'a' - 'A';
    }
    bool isLetter = c >= 'a' && c <= 'z';
    bool isDigit = c >= '0' && c <= '9';
    if (isLetter || c == '_' || (isDigit && j > 0)) {
      m_name[j++] = c;
    } else if (c == ' ' || c == '-') {
      m_name[j++] = '_';
    }
  }
  m_name[j] = 0;
}

}

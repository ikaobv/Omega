#ifndef QR_PAYLOAD_H
#define QR_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

namespace QR {

/* What is imported, put together from one or several QR codes.
 *
 * The codes of herramientas/generador-qr.html begin with a header of ASCII
 * characters, followed by a part of the content:
 *
 *   | "DI1" | type: L, P or D | CRC32: 8 digits | part: 2 | parts: 2 | bytes |
 *
 * Numbers are hexadecimal, in upper case, and the first part is 0. The CRC32,
 * the one of zip and PNG files, is that of the whole content: it identifies
 * what the part belongs to, and tells whether the result is right. The content
 * is a formula for 'L'. For 'P' it's the name of the script, without extension,
 * a line feed and the script. For 'D' it's a table, see DataTable. All parts but the last have the same length.
 *
 * Any other code is taken as a whole. */

class Payload {
public:
  enum class Type {
    None,
    Latex,
    Python,
    Data
  };
  enum class Status {
    AlreadyKnown,
    NewPart,
    Complete,
    // The parts have been forgotten
    Corrupted,
    TooLong
  };
  static constexpr size_t k_maxSize = 24*1024; // The storage has 32 KB
  static constexpr int k_maxNumberOfParts = 255;
  static constexpr size_t k_maxNameSize = 16;

  Payload() : m_expectedType(Type::None) { reset(); }
  Payload(const Payload &) = delete;
  void reset();
  /* What a code without header is, instead of guessing it. Not changed by
   * reset. */
  void setExpectedType(Type type) { m_expectedType = type; }
  Status add(const char * code, size_t length);
  Type type() const { return m_type; }
  int numberOfParts() const { return m_numberOfParts; }
  int numberOfReadParts() const { return m_numberOfReadParts; }
  bool isPartRead(int i) const { return m_lengths[i] != 0; }
  // Once complete
  const char * text() const { return m_buffer + m_textOffset; }
  /* The content of the record of a script: its status and its text. The byte
   * before the text is never used by the text. */
  const char * scriptRecord(char status) { m_buffer[static_cast<int>(m_textOffset) - 1] = status; return text() - 1; }
  size_t textLength() const { return m_length - m_textOffset; }
  const char * name() const { return m_name; } // Can be used for a script
  static uint32_t CRC32(const char * data, size_t length);
private:
  static constexpr size_t k_headerSize = 16;
  Status finish();
  void decodeLatin1();
  void cleanText();
  void setName(const char * name, size_t length);
  char m_bytes[k_maxSize + 2];
  char * const m_buffer = m_bytes + 1;
  char m_name[k_maxNameSize];
  uint16_t m_lengths[k_maxNumberOfParts];
  size_t m_length;
  size_t m_partSize; // 0 if unknown
  size_t m_textOffset;
  uint32_t m_crc;
  int m_numberOfParts;
  int m_numberOfReadParts;
  Type m_type;
  Type m_expectedType;
};

}

#endif

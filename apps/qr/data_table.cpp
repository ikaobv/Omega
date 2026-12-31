#include "data_table.h"
#include <algorithm>
#include <cmath>
#include <float.h>
#include <stdlib.h>
#include <string.h>

namespace QR {

constexpr int DataTable::k_maxNumberOfRows;
constexpr int DataTable::k_maxNumberOfColumns;

static bool isDigit(char c) {
  return c >= '0' && c <= '9';
}

static bool isSpace(char c) {
  return c == ' ' || c == '\t' || c == '\r';
}

static bool readNumber(const char * text, int length, bool hasDecimalCommas, double * result) {
  // strtod would accept more than numbers, such as "nan" or "0x1"
  char buffer[40];
  if (length <= 0 || length >= static_cast<int>(sizeof(buffer))) {
    return false;
  }
  for (int i = 0; i < length; i++) {
    char c = text[i] == ',' && hasDecimalCommas ? '.' : text[i];
    if (!isDigit(c) && c != '.' && c != '+' && c != '-' && c != 'e' && c != 'E') {
      return false;
    }
    buffer[i] = c;
  }
  buffer[length] = 0;
  char * end;
  *result = strtod(buffer, &end);
  // The apps make floats of the numbers
  return end == buffer + length && std::fabs(*result) <= FLT_MAX;
}

// Whether the line has anything that isn't in a number
static bool hasTitles(const char * line) {
  for (const char * c = line; *c != 0 && *c != '\n'; c++) {
    if (!isDigit(*c) && !isSpace(*c) && strchr("+-.,;eE", *c) == nullptr) {
      return true;
    }
  }
  return false;
}

static bool usesDecimalCommas(const char * text) {
  bool hasComma = false;
  bool hasOtherSeparator = false;
  for (const char * c = text; *c != 0; c++) {
    if (*c == '.') {
      return false;
    }
    if (*c == ',') {
      hasComma = true;
      if (!isDigit(c[1])) {
        return false;
      }
    }
    hasOtherSeparator = hasOtherSeparator || *c == ';' || (isSpace(*c) && c[1] != 0 && c[1] != '\n' && !isSpace(c[1]) && c > text && c[-1] != '\n' && c[-1] != ';');
  }
  return hasComma && hasOtherSeparator;
}

I18n::Message DataTable::parse(const char * text) {
  m_numberOfRows = 0;
  m_numberOfColumns = 0;
  const char * line = text;
  const char * secondLine = strchr(text, '\n');
  if (secondLine != nullptr && hasTitles(text)) {
    line = secondLine + 1;
  }
  bool hasDecimalCommas = usesDecimalCommas(line);
  while (*line != 0) {
    const char * end = strchr(line, '\n');
    if (end == nullptr) {
      end = line + strlen(line);
    }
    double values[k_maxNumberOfColumns];
    int numberOfColumns = 0;
    bool isValid = true;
    const char * c = line;
    while (true) {
      while (c < end && isSpace(*c)) {
        c++;
      }
      if (c == end) {
        break;
      }
      const char * start = c;
      while (c < end && !isSpace(*c) && *c != ';' && (*c != ',' || hasDecimalCommas)) {
        c++;
      }
      double value;
      if (!readNumber(start, c - start, hasDecimalCommas, &value)) {
        isValid = false;
        break;
      }
      if (numberOfColumns == k_maxNumberOfColumns) {
        return I18n::Message::QRDataTooLong;
      }
      values[numberOfColumns++] = value;
      while (c < end && isSpace(*c)) {
        c++;
      }
      if (c < end && (*c == ';' || (*c == ',' && !hasDecimalCommas))) {
        c++;
      }
    }
    if (!isValid) {
      return I18n::Message::QRNotData;
    }
    if (numberOfColumns > 0) {
      if (m_numberOfRows == k_maxNumberOfRows) {
        return I18n::Message::QRDataTooLong;
      }
      if (m_numberOfRows > 0 && numberOfColumns != m_numberOfColumns) {
        return I18n::Message::QRNotData;
      }
      m_numberOfColumns = numberOfColumns;
      for (int i = 0; i < numberOfColumns; i++) {
        m_values[i][m_numberOfRows] = values[i];
      }
      m_numberOfRows++;
    }
    line = *end == 0 ? end : end + 1;
  }
  return m_numberOfRows == 0 ? I18n::Message::QRNotData : I18n::Message::Default;
}

}

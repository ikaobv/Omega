#ifndef QR_DATA_TABLE_H
#define QR_DATA_TABLE_H

#include <apps/i18n.h>

namespace QR {

/* One or two columns of numbers. In the text, there is a row per line, and a
 * semicolon, spaces or a comma between the numbers. As in a spreadsheet, the
 * first row can have titles. Commas are the decimal separators of the text if
 * something else separates the columns and no number has a point. */

class DataTable {
public:
  static constexpr int k_maxNumberOfRows = 100;
  static constexpr int k_maxNumberOfColumns = 2;
  DataTable() : m_numberOfRows(0), m_numberOfColumns(0) {}
  // Return the error, or Default
  I18n::Message parse(const char * text);
  int numberOfRows() const { return m_numberOfRows; }
  int numberOfColumns() const { return m_numberOfColumns; }
  double value(int row, int column) const { return m_values[column][row]; }
private:
  double m_values[k_maxNumberOfColumns][k_maxNumberOfRows];
  int m_numberOfRows;
  int m_numberOfColumns;
};

// The tables of the Statistics and Regression apps
class DataDelegate {
public:
  // Return why the data can't be used, or Default
  virtual I18n::Message checkData(const DataTable * table) const = 0;
  virtual void importData(const DataTable * table) = 0;
};

}

#endif

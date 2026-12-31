#include <quiz.h>
#include <string>
#include "../data_table.h"

namespace QR {

static void assert_table(const char * text, int numberOfRows, int numberOfColumns, const double * values) {
  static DataTable table;
  quiz_assert(table.parse(text) == I18n::Message::Default);
  quiz_assert(table.numberOfRows() == numberOfRows && table.numberOfColumns() == numberOfColumns);
  for (int i = 0; i < numberOfRows; i++) {
    for (int j = 0; j < numberOfColumns; j++) {
      quiz_assert(table.value(i, j) == values[i * numberOfColumns + j]);
    }
  }
}

static void assert_error(const char * text, I18n::Message error) {
  static DataTable table;
  quiz_assert(table.parse(text) == error);
}

QUIZ_CASE(qr_data_table) {
  constexpr double pairs[] = {1.5, 2.0, -3.0, 4e3};
  assert_table("1.5;2\n-3;4e3", 2, 2, pairs);
  assert_table("1.5,2\n-3,4e3\n", 2, 2, pairs);
  assert_table("1.5, 2\n-3, 4000\n\n", 2, 2, pairs);
  assert_table("1.5\t2\r\n-3\t4000\r\n", 2, 2, pairs);
  assert_table("  1.5   2 \n -3 4000", 2, 2, pairs);
  // Decimal commas
  assert_table("1,5;2\n-3;4e3", 2, 2, pairs);
  assert_table("1,5 2,0\n-3,0 4000", 2, 2, pairs);
  // Titles
  assert_table("x;y\n1,5;2\n-3;4000", 2, 2, pairs);
  assert_table("Peso (kg), altura\n1.5,2\n-3,4000", 2, 2, pairs);
  constexpr double column[] = {1.0, 2.0, 3.0};
  assert_table("1\n2\n3", 3, 1, column);
  assert_table("V\n1\n2\n3\n", 3, 1, column);
}

QUIZ_CASE(qr_data_table_errors) {
  assert_error("", I18n::Message::QRNotData);
  assert_error("\n\n", I18n::Message::QRNotData);
  assert_error("print(1)", I18n::Message::QRNotData);
  assert_error("x;y\n1;2\na;3", I18n::Message::QRNotData);
  assert_error("1;2\n3", I18n::Message::QRNotData);
  assert_error("1;;2\n3;4", I18n::Message::QRNotData);
  assert_error("1\nnan", I18n::Message::QRNotData);
  assert_error("1\n0x10", I18n::Message::QRNotData);
  assert_error("1\n1e60", I18n::Message::QRNotData);
  assert_error("1\n--2", I18n::Message::QRNotData);
  assert_error("1;2;3", I18n::Message::QRDataTooLong);
  std::string rows;
  for (int i = 0; i < DataTable::k_maxNumberOfRows; i++) {
    rows += "1;2\n";
  }
  static DataTable table;
  quiz_assert(table.parse(rows.c_str()) == I18n::Message::Default && table.numberOfRows() == DataTable::k_maxNumberOfRows);
  assert_error((rows + "1;2").c_str(), I18n::Message::QRDataTooLong);
}

}

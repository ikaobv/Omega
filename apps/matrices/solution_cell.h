#ifndef MATRICES_SOLUTION_CELL_H
#define MATRICES_SOLUTION_CELL_H

#include "solution_text.h"
#include <escher/highlight_cell.h>

namespace Matrices {

class SolutionCell : public HighlightCell {
public:
  SolutionCell() : HighlightCell(), m_item{}, m_offset(0) {}
  SolutionItem * item() { return &m_item; }
  // Horizontal scrolling, for what is wider than the screen
  void setOffset(KDCoordinate offset) { m_offset = offset; }
  void drawRect(KDContext * ctx, KDRect rect) const override;
  const char * text() const override { return m_item.text; }
  static KDSize ContentSize(const SolutionItem * item);
private:
  static constexpr const KDFont * k_font = KDFont::SmallFont;
  static constexpr KDCoordinate k_glyphWidth = 7;
  static constexpr KDCoordinate k_glyphHeight = 14;
  static constexpr KDCoordinate k_horizontalMargin = 10;
  static constexpr KDCoordinate k_verticalMargin = 5;
  static constexpr KDCoordinate k_noteMargin = 15;
  static constexpr KDCoordinate k_columnMargin = 12;
  static constexpr KDCoordinate k_bracketMargin = 6;
  static constexpr KDCoordinate k_bracketWidth = 4;
  static constexpr KDCoordinate k_rowMargin = 3;
  static constexpr KDCoordinate k_fractionHeight = 2 * k_glyphHeight + 1;
  static constexpr KDCoordinate k_arrowSize = 5;
  // With more rows, 1/2 is written on one line so that the matrix fits
  static constexpr int k_maxNumberOfRowsWithTallFractions = 4;

  static bool HasTallFraction(const ValueMatrix & matrix, const Value & value) { return value.isExact() && !value.isInteger() && matrix.numberOfRows() <= k_maxNumberOfRowsWithTallFractions; }
  static KDCoordinate ValueWidth(const ValueMatrix & matrix, const Value & value);
  static KDCoordinate ColumnWidth(const ValueMatrix & matrix, int j);
  static KDCoordinate RowHeight(const ValueMatrix & matrix, int i);
  static KDSize MatrixSize(const ValueMatrix & matrix);
  void drawMatrix(KDContext * ctx, KDPoint origin, KDColor background) const;
  void drawValue(KDContext * ctx, const Value & value, KDRect frame, KDColor color, KDColor background) const;
  void drawArrow(KDContext * ctx, bool toTheRight, KDColor background) const;
  SolutionItem m_item;
  KDCoordinate m_offset;
};

}

#endif

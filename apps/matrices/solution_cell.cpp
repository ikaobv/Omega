#include "solution_cell.h"
#include <escher/palette.h>
#include <algorithm>
#include <string.h>

namespace Matrices {

struct FractionText {
  // Split "-1/2" in "-1" and "2"
  FractionText(const Value & value) {
    value.serialize(numerator, Value::k_textSize);
    char * slash = strchr(numerator, '/');
    assert(slash != nullptr);
    *slash = 0;
    denominator = slash + 1;
  }
  char numerator[Value::k_textSize];
  const char * denominator;
};

KDCoordinate SolutionCell::ValueWidth(const ValueMatrix & matrix, const Value & value) {
  if (HasTallFraction(matrix, value)) {
    FractionText fraction(value);
    return k_glyphWidth * std::max(strlen(fraction.numerator), strlen(fraction.denominator));
  }
  char buffer[Value::k_textSize];
  value.serialize(buffer, Value::k_textSize);
  return k_font->stringSize(buffer).width();
}

KDCoordinate SolutionCell::ColumnWidth(const ValueMatrix & matrix, int j) {
  KDCoordinate width = 0;
  for (int i = 0; i < matrix.numberOfRows(); i++) {
    width = std::max(width, ValueWidth(matrix, matrix.value(i, j)));
  }
  return width;
}

KDCoordinate SolutionCell::RowHeight(const ValueMatrix & matrix, int i) {
  for (int j = 0; j < matrix.numberOfColumns(); j++) {
    if (HasTallFraction(matrix, matrix.value(i, j))) {
      return k_fractionHeight + k_rowMargin;
    }
  }
  return k_glyphHeight + k_rowMargin;
}

KDSize SolutionCell::MatrixSize(const ValueMatrix & matrix) {
  KDCoordinate width = 2 * k_bracketMargin + (matrix.numberOfColumns() - 1) * k_columnMargin;
  for (int j = 0; j < matrix.numberOfColumns(); j++) {
    width += ColumnWidth(matrix, j);
  }
  KDCoordinate height = k_rowMargin;
  for (int i = 0; i < matrix.numberOfRows(); i++) {
    height += RowHeight(matrix, i);
  }
  return KDSize(width, height);
}

KDSize SolutionCell::ContentSize(const SolutionItem * item) {
  KDCoordinate width = k_font->stringSize(item->text).width();
  KDCoordinate height = 2 * k_verticalMargin + k_glyphHeight;
  if (item->hasMatrix) {
    KDSize matrixSize = MatrixSize(item->matrix);
    width = std::max(width, matrixSize.width());
    height += k_verticalMargin + matrixSize.height();
  }
  return KDSize(width + 2 * k_horizontalMargin, height);
}

void SolutionCell::drawValue(KDContext * ctx, const Value & value, KDRect frame, KDColor color, KDColor background) const {
  // Centered in its frame
  if (HasTallFraction(m_item.matrix, value)) {
    FractionText fraction(value);
    KDCoordinate width = ValueWidth(m_item.matrix, value);
    KDCoordinate y = frame.y() + (frame.height() - k_fractionHeight) / 2;
    ctx->drawString(fraction.numerator, KDPoint(frame.x() + (frame.width() - k_font->stringSize(fraction.numerator).width()) / 2, y), k_font, color, background);
    ctx->fillRect(KDRect(frame.x() + (frame.width() - width) / 2 - 1, y + k_glyphHeight, width + 2, 1), color);
    ctx->drawString(fraction.denominator, KDPoint(frame.x() + (frame.width() - k_font->stringSize(fraction.denominator).width()) / 2, y + k_glyphHeight + 1), k_font, color, background);
    return;
  }
  char buffer[Value::k_textSize];
  value.serialize(buffer, Value::k_textSize);
  ctx->drawString(buffer, KDPoint(frame.x() + (frame.width() - k_font->stringSize(buffer).width()) / 2, frame.y() + (frame.height() - k_glyphHeight) / 2), k_font, color, background);
}

void SolutionCell::drawMatrix(KDContext * ctx, KDPoint origin, KDColor background) const {
  const ValueMatrix & matrix = m_item.matrix;
  KDSize size = MatrixSize(matrix);
  KDColor lineColor = Palette::PrimaryText;
  ctx->fillRect(KDRect(origin, 1, size.height()), lineColor);
  ctx->fillRect(KDRect(origin.x() + size.width() - 1, origin.y(), 1, size.height()), lineColor);
  if (!m_item.isDeterminant) {
    for (KDCoordinate y : {origin.y(), static_cast<KDCoordinate>(origin.y() + size.height() - 1)}) {
      ctx->fillRect(KDRect(origin.x(), y, k_bracketWidth, 1), lineColor);
      ctx->fillRect(KDRect(origin.x() + size.width() - k_bracketWidth, y, k_bracketWidth, 1), lineColor);
    }
  }
  KDCoordinate x = origin.x() + k_bracketMargin;
  for (int j = 0; j < matrix.numberOfColumns(); j++) {
    if (j > 0 && j == matrix.separator()) {
      ctx->fillRect(KDRect(x - k_columnMargin / 2, origin.y(), 1, size.height()), Palette::SecondaryText);
    }
    KDCoordinate width = ColumnWidth(matrix, j);
    KDCoordinate y = origin.y() + k_rowMargin;
    for (int i = 0; i < matrix.numberOfRows(); i++) {
      KDCoordinate height = RowHeight(matrix, i);
      drawValue(ctx, matrix.value(i, j), KDRect(x, y, width, height - k_rowMargin), i == m_item.highlightedRow ? Palette::AccentText : Palette::PrimaryText, background);
      y += height;
    }
    x += width + k_columnMargin;
  }
}

void SolutionCell::drawArrow(KDContext * ctx, bool toTheRight, KDColor background) const {
  // There is more to see on this side
  KDCoordinate y = bounds().height() / 2;
  ctx->fillRect(KDRect(toTheRight ? bounds().width() - k_arrowSize - 3 : 0, y - k_arrowSize - 1, k_arrowSize + 3, 2 * k_arrowSize + 3), background);
  for (KDCoordinate i = 0; i < k_arrowSize; i++) {
    KDCoordinate x = toTheRight ? bounds().width() - 2 - i : 1 + i;
    ctx->fillRect(KDRect(x, y - i, 1, 2 * i + 1), Palette::AccentText);
  }
}

void SolutionCell::drawRect(KDContext * ctx, KDRect rect) const {
  KDColor background = isHighlighted() ? Palette::ListCellBackgroundSelected : Palette::ListCellBackground;
  ctx->fillRect(bounds(), background);
  KDCoordinate contentWidth = ContentSize(&m_item).width();
  KDCoordinate offset = std::max(0, std::min<int>(m_offset, contentWidth - bounds().width()));
  KDCoordinate x = k_horizontalMargin - offset;
  // The text only moves if it is too long itself
  int hiddenTextWidth = k_font->stringSize(m_item.text).width() + 2 * k_horizontalMargin - bounds().width();
  KDCoordinate textX = k_horizontalMargin - std::max(0, std::min<int>(offset, hiddenTextWidth));
  KDCoordinate textEnd = ctx->drawString(m_item.text, KDPoint(textX, k_verticalMargin), k_font, Palette::PrimaryText, background).x();
  KDCoordinate noteWidth = k_font->stringSize(m_item.note).width();
  KDCoordinate noteX = bounds().width() - k_horizontalMargin - noteWidth;
  if (noteX >= textEnd + k_noteMargin) {
    ctx->drawString(m_item.note, KDPoint(noteX, k_verticalMargin), k_font, Palette::SecondaryText, background);
  }
  if (m_item.hasMatrix) {
    drawMatrix(ctx, KDPoint(x, 2 * k_verticalMargin + k_glyphHeight), background);
  }
  ctx->fillRect(KDRect(0, bounds().height() - 1, bounds().width(), 1), Palette::ListCellBorder);
  if (offset > 0) {
    drawArrow(ctx, false, background);
  }
  if (offset < contentWidth - bounds().width()) {
    drawArrow(ctx, true, background);
  }
}

}

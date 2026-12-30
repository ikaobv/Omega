#include <kandinsky/font.h>
extern "C" {
#include <kandinsky/fonts/code_points.h>
}
#include <ion.h>
#include <ion/unicode/utf8_decoder.h>
#include <assert.h>

constexpr static int k_tabCharacterWidth = 4;

KDSize KDFont::stringSizeUntil(const char * text, const char * limit) const {
  if (text == nullptr || (limit != nullptr && text >= limit)) {
    return KDSizeZero;
  }
  KDSize stringSize = KDSize(0, m_glyphSize.height());

  UTF8Decoder decoder(text);
  const char * currentStringPosition = decoder.stringPosition();
  CodePoint codePoint = decoder.nextCodePoint();
  while (codePoint != UCodePointNull && (limit == nullptr || currentStringPosition < limit)) {
    KDSize cSize = KDSize(m_glyphSize.width(), 0);
    if (codePoint == UCodePointLineFeed) {
      cSize = KDSize(0, m_glyphSize.height());
    } else if (codePoint == UCodePointTabulation) {
      cSize = KDSize(k_tabCharacterWidth * m_glyphSize.width(), 0);
    } else if (codePoint.isCombining()) {
      cSize = KDSizeZero;
    }
    stringSize = KDSize(stringSize.width() + cSize.width(), stringSize.height() + cSize.height());
    currentStringPosition = decoder.stringPosition();
    codePoint = decoder.nextCodePoint();
  }
  assert(stringSize.width() >= 0 && stringSize.height() >= 0);
  return stringSize;
}

/* The font only has the combining diacritical marks. The letters with a mark
 * which are written with a single code point, as most text from the outside
 * does, are drawn with their two parts. */
struct LetterWithMark {
  uint16_t codePoint;
  char letter;
  uint16_t mark;
};

static constexpr LetterWithMark s_lettersWithMarks[] = {
  {0xC0, 'A', 0x300}, {0xC1, 'A', 0x301}, {0xC2, 'A', 0x302}, {0xC3, 'A', 0x303},
  {0xC4, 'A', 0x308}, {0xC5, 'A', 0x30A}, {0xC7, 'C', 0x327}, {0xC8, 'E', 0x300},
  {0xC9, 'E', 0x301}, {0xCA, 'E', 0x302}, {0xCB, 'E', 0x308}, {0xCC, 'I', 0x300},
  {0xCD, 'I', 0x301}, {0xCE, 'I', 0x302}, {0xCF, 'I', 0x308}, {0xD1, 'N', 0x303},
  {0xD2, 'O', 0x300}, {0xD3, 'O', 0x301}, {0xD4, 'O', 0x302}, {0xD5, 'O', 0x303},
  {0xD6, 'O', 0x308}, {0xD9, 'U', 0x300}, {0xDA, 'U', 0x301}, {0xDB, 'U', 0x302},
  {0xDC, 'U', 0x308}, {0xDD, 'Y', 0x301}, {0xE0, 'a', 0x300}, {0xE1, 'a', 0x301},
  {0xE2, 'a', 0x302}, {0xE3, 'a', 0x303}, {0xE4, 'a', 0x308}, {0xE5, 'a', 0x30A},
  {0xE7, 'c', 0x327}, {0xE8, 'e', 0x300}, {0xE9, 'e', 0x301}, {0xEA, 'e', 0x302},
  {0xEB, 'e', 0x308}, {0xEC, 'i', 0x300}, {0xED, 'i', 0x301}, {0xEE, 'i', 0x302},
  {0xEF, 'i', 0x308}, {0xF1, 'n', 0x303}, {0xF2, 'o', 0x300}, {0xF3, 'o', 0x301},
  {0xF4, 'o', 0x302}, {0xF5, 'o', 0x303}, {0xF6, 'o', 0x308}, {0xF9, 'u', 0x300},
  {0xFA, 'u', 0x301}, {0xFB, 'u', 0x302}, {0xFC, 'u', 0x308}, {0xFD, 'y', 0x301},
  {0xFF, 'y', 0x308}, {0x106, 'C', 0x301}, {0x107, 'c', 0x301}, {0x108, 'C', 0x302},
  {0x109, 'c', 0x302}, {0x11C, 'G', 0x302}, {0x11D, 'g', 0x302}, {0x122, 'G', 0x327},
  {0x123, 'g', 0x327}, {0x124, 'H', 0x302}, {0x125, 'h', 0x302}, {0x128, 'I', 0x303},
  {0x129, 'i', 0x303}, {0x134, 'J', 0x302}, {0x135, 'j', 0x302}, {0x136, 'K', 0x327},
  {0x137, 'k', 0x327}, {0x139, 'L', 0x301}, {0x13A, 'l', 0x301}, {0x13B, 'L', 0x327},
  {0x13C, 'l', 0x327}, {0x143, 'N', 0x301}, {0x144, 'n', 0x301}, {0x145, 'N', 0x327},
  {0x146, 'n', 0x327}, {0x150, 'O', 0x30B}, {0x151, 'o', 0x30B}, {0x154, 'R', 0x301},
  {0x155, 'r', 0x301}, {0x156, 'R', 0x327}, {0x157, 'r', 0x327}, {0x15A, 'S', 0x301},
  {0x15B, 's', 0x301}, {0x15C, 'S', 0x302}, {0x15D, 's', 0x302}, {0x15E, 'S', 0x327},
  {0x15F, 's', 0x327}, {0x162, 'T', 0x327}, {0x163, 't', 0x327}, {0x168, 'U', 0x303},
  {0x169, 'u', 0x303}, {0x16E, 'U', 0x30A}, {0x16F, 'u', 0x30A}, {0x170, 'U', 0x30B},
  {0x171, 'u', 0x30B}, {0x174, 'W', 0x302}, {0x175, 'w', 0x302}, {0x176, 'Y', 0x302},
  {0x177, 'y', 0x302}, {0x178, 'Y', 0x308}, {0x179, 'Z', 0x301}, {0x17A, 'z', 0x301},
};

static const LetterWithMark * letterWithMark(CodePoint codePoint) {
  for (const LetterWithMark & l : s_lettersWithMarks) {
    if (codePoint == l.codePoint) {
      return &l;
    }
  }
  return nullptr;
}

void KDFont::setGlyphGrayscalesForCodePoint(CodePoint codePoint, GlyphBuffer * glyphBuffer) const {
  if (indexForCodePoint(codePoint) == IndexForReplacementCharacterCodePoint) {
    const LetterWithMark * l = letterWithMark(codePoint);
    if (l != nullptr) {
      setGlyphGrayscalesForCodePoint(l->letter, glyphBuffer);
      accumulateGlyphGrayscalesForCodePoint(l->mark, glyphBuffer);
      return;
    }
  }
  fetchGrayscaleGlyphAtIndex(indexForCodePoint(codePoint), glyphBuffer->grayscaleBuffer());
}

void KDFont::accumulateGlyphGrayscalesForCodePoint(CodePoint codePoint, GlyphBuffer * glyphBuffer) const {
  uint8_t * grayscaleBuffer = glyphBuffer->grayscaleBuffer();
  uint8_t * accumulationGrayscaleBuffer = glyphBuffer->secondaryGrayscaleBuffer();
  fetchGrayscaleGlyphAtIndex(indexForCodePoint(codePoint), accumulationGrayscaleBuffer);
  for (int i=0; i<m_glyphSize.width()*m_glyphSize.height(); i++) {
    grayscaleBuffer[i] |= accumulationGrayscaleBuffer[i];
  }
}

void KDFont::fetchGrayscaleGlyphAtIndex(KDFont::GlyphIndex index, uint8_t * grayscaleBuffer) const {
  Ion::decompress(
    compressedGlyphData(index),
    grayscaleBuffer,
    compressedGlyphDataSize(index),
    m_glyphSize.width() * m_glyphSize.height() * k_bitsPerPixel/8
  );
}

void KDFont::colorizeGlyphBuffer(const RenderPalette * renderPalette, GlyphBuffer * glyphBuffer) const {
  /* Since a grayscale value is smaller than a color value (see assertion), we
   * can store the temporary grayscale values in the output pixel buffer.
   * What's great is that now, if we fill the pixel buffer right-to-left with
   * colors derived from the temporary grayscale values, we will never overwrite
   * the remaining grayscale values since those are smaller. So we can avoid a
   * separate buffer for the temporary grayscale values. */
  assert(k_bitsPerPixel < 8*sizeof(KDColor));

  uint8_t * grayscaleBuffer = glyphBuffer->grayscaleBuffer();
  KDColor * colorBuffer = glyphBuffer->colorBuffer();

  uint8_t mask = (0xFF >> (8-k_bitsPerPixel));
  int pixelIndex = m_glyphSize.width() * m_glyphSize.height() - 1; // Let's start at the final pixel
  int grayscaleByteIndex = pixelIndex * k_bitsPerPixel / 8;
  while (pixelIndex >= 0) {
    assert(grayscaleByteIndex == pixelIndex * k_bitsPerPixel / 8);
    uint8_t grayscaleByte = grayscaleBuffer[grayscaleByteIndex--]; // We consume a grayscale byte...
    for (int j=0; j<8/k_bitsPerPixel; j++) { // .. and we'll output 8/k_bits pixels
      uint8_t grayscale = grayscaleByte & mask;
      grayscaleByte = grayscaleByte >> k_bitsPerPixel;
      assert(pixelIndex >= 0);
      colorBuffer[pixelIndex--] = renderPalette->colorAtIndex(grayscale);
    }
  }
}

KDFont::GlyphIndex KDFont::indexForCodePoint(CodePoint c) const {
#define USE_BINARY_SEARCH 0
#if USE_BINARY_SEARCH
  int lowerBound = 0;
  int upperBound = m_tableLength;
  while (true) {
    int currentIndex = (lowerBound+upperBound)/2;
    // printf("Considering %d in [%d,%d]\n", currentIndex, lowerBound, upperBound);
    const CodePointIndexPair * currentPair = m_table + currentIndex;
    const CodePointIndexPair * nextPair = (currentIndex + 1) < m_tableLength ? currentPair + 1 : nullptr;
    // printf("At this point, currentPair->codePoint() = %d and c = %d\n", currentPair->codePoint(), c);
    if (currentPair->codePoint() == c) {
      return currentPair->glyphIndex();
    } else if (currentPair->codePoint() > c) {
      // We need to look below
      if (upperBound == currentIndex) {
        // There's nothing below. Error out.
        return 0;
      }
      upperBound = currentIndex;
      continue;
    } else if (nextPair == nullptr) {
      return 0;
    } else if (nextPair->codePoint() == c) {
      return nextPair->glyphIndex();
    } else if (nextPair->codePoint() < c) {
      // We need to look above
      if (lowerBound == currentIndex) {
        // There's nothing above. Error out.
        return 0;
      }
      lowerBound = currentIndex;
      continue;
    } else {
      // At this point,
      // currentPair->codePoint < c && nextPair != nullptr && nextPair->codePoint > c
      // Yay, it's over!
      // There can be an empty space between the currentPair and the nextPair
      // e.g. currentPair(3,1) and nextPair(9, 4)
      // means value at codePoints 3, 4, 5, 6, 7, 8, 9
      //     are glyph identifiers 1, ?, ?, ?, ?, ?, 4
      //                 solved as 1, 2, 3, 0, 0, 0, 4

      // Let's hunt down the zeroes
      CodePoint lastCodePointOfCurrentPair = currentPair->codePoint() + (nextPair->glyphIndex() - currentPair->glyphIndex() - 1);
      if (c > lastCodePointOfCurrentPair) {
        return 0;
      }
      return currentPair->glyphIndex() + (c - currentPair->codePoint());
    }
  }
#else
  const CodePointIndexPair * currentPair = m_table;
  const CodePointIndexPair * endPair = m_table + m_tableLength - 1;
  if (c < currentPair->codePoint()) {
    goto NoMatchingGlyph;
  }
  while (currentPair < endPair) {
    const CodePointIndexPair * nextPair = currentPair + 1;
    if (c < nextPair->codePoint()) {
      CodePoint lastCodePointOfCurrentPair = currentPair->codePoint() + (nextPair->glyphIndex() - currentPair->glyphIndex() - 1);
      if (c > lastCodePointOfCurrentPair) {
        goto NoMatchingGlyph;
      }
      return currentPair->glyphIndex() + (c - currentPair->codePoint());
    }
    currentPair = nextPair;
  }
  if (endPair->codePoint() == c) {
    return endPair->glyphIndex();
  }
  NoMatchingGlyph:
  assert(CodePoints[IndexForReplacementCharacterCodePoint] == 0xFFFD);
  return IndexForReplacementCharacterCodePoint;
#endif
}

bool KDFont::CanBeWrittenWithGlyphs(const char * text) {
  UTF8Decoder decoder(text);
  CodePoint cp = decoder.nextCodePoint();
  while(cp != UCodePointNull) {
    if (letterWithMark(cp) != nullptr) {
      cp = decoder.nextCodePoint();
      continue;
    }
    if (LargeFont->indexForCodePoint(cp) == KDFont::IndexForReplacementCharacterCodePoint
     || SmallFont->indexForCodePoint(cp) == KDFont::IndexForReplacementCharacterCodePoint)
    {
      return false;
    }
    cp = decoder.nextCodePoint();
  }
  return true;
}

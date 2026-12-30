#include <initializer_list>
#include <quiz.h>
#include <string.h>
#include <kandinsky.h>
#include <assert.h>

static constexpr KDFont::CodePointIndexPair table[] = {
  KDFont::CodePointIndexPair(3, 1), // CodePoint, identifier
  KDFont::CodePointIndexPair(9, 4),
  KDFont::CodePointIndexPair(12, 5),
  KDFont::CodePointIndexPair(14, 7)
};

constexpr KDFont testFont(4, table, 10, 10, nullptr, nullptr);

constexpr int numberOfTests = 16;
const KDFont::GlyphIndex index_for_code_point[numberOfTests] = {
   KDFont::IndexForReplacementCharacterCodePoint,
   KDFont::IndexForReplacementCharacterCodePoint,
   KDFont::IndexForReplacementCharacterCodePoint,
   1,
   2,
   3,
   KDFont::IndexForReplacementCharacterCodePoint,
   KDFont::IndexForReplacementCharacterCodePoint,
   KDFont::IndexForReplacementCharacterCodePoint,
   4,
   KDFont::IndexForReplacementCharacterCodePoint,
   KDFont::IndexForReplacementCharacterCodePoint,
   5,
   6,
   7,
   KDFont::IndexForReplacementCharacterCodePoint,
};

QUIZ_CASE(kandinsky_font_index_for_code_point) {
  for (int i=0; i<numberOfTests; i++) {
    KDFont::GlyphIndex result = testFont.indexForCodePoint(i);
    quiz_assert(result == index_for_code_point[i]);
  }
}

QUIZ_CASE(kandinsky_font_letters_with_marks) {
  // "é" is drawn as "e" and a combining acute accent
  KDFont::GlyphBuffer single;
  KDFont::GlyphBuffer combined;
  KDFont::GlyphBuffer replacement;
  for (const KDFont * font : {KDFont::LargeFont, KDFont::SmallFont}) {
    int length = font->glyphSize().width() * font->glyphSize().height() / 2;
    font->setGlyphGrayscalesForCodePoint(0xE9, &single);
    font->setGlyphGrayscalesForCodePoint('e', &combined);
    font->accumulateGlyphGrayscalesForCodePoint(0x301, &combined);
    font->setGlyphGrayscalesForCodePoint(0xFFFD, &replacement);
    quiz_assert(memcmp(single.grayscaleBuffer(), combined.grayscaleBuffer(), length) == 0);
    quiz_assert(memcmp(single.grayscaleBuffer(), replacement.grayscaleBuffer(), length) != 0);
    // What the font does not have
    font->setGlyphGrayscalesForCodePoint(0x4E2D, &single);
    quiz_assert(memcmp(single.grayscaleBuffer(), replacement.grayscaleBuffer(), length) == 0);
  }
  quiz_assert(KDFont::CanBeWrittenWithGlyphs("a\xC3\xB1o"));
  quiz_assert(!KDFont::CanBeWrittenWithGlyphs("\xE4\xB8\xAD"));
}

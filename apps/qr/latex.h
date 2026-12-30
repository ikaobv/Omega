#ifndef QR_LATEX_H
#define QR_LATEX_H

#include <apps/i18n.h>
#include <stddef.h>

namespace QR {

/* Converts a LaTeX formula to something that can be typed in the calculator,
 * such as "\frac{\sin(x)}{2}" to "sin(x)/2", or in a Python script. */

enum class LatexTarget {
  /* Fractions and exponents are surrounded by the parentheses of the layouts,
   * which are not displayed: see UCodePointLeftSystemParenthesis. */
  Calculator,
  Python
};

/* Return the message of an error, or I18n::Message::Default if it succeeded.
 * What can't be converted faithfully is refused: a formula that looks right but
 * gives something else would be worse than none. unknownCommand is the command
 * that has been refused, if any. */
I18n::Message ConvertLatex(const char * latex, LatexTarget target, char * buffer, size_t bufferSize, char * unknownCommand = nullptr, size_t unknownCommandSize = 0);

}

#endif

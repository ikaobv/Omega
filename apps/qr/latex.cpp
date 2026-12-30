#include "latex.h"
#include <algorithm>
#include <assert.h>
#include <string.h>
#include <string>

namespace QR {

using std::string;

namespace {

// A part of the result, and how tightly its main operator binds

struct Piece {
  enum Binding {
    Relation,
    Sum,
    Product,
    Power,
    Atom
  };
  string text;
  Binding binding = Atom;
  bool isNumber = false; // Digits only
  bool isFraction = false;
};

struct Name {
  const char * latex;
  const char * calculator;
  const char * python;
};

// Functions of one variable, whose parentheses are optional in LaTeX
constexpr Name k_functions[] = {
  {"sin", "sin", "sin"},
  {"cos", "cos", "cos"},
  {"tan", "tan", "tan"},
  {"tg", "tan", "tan"},
  {"sen", "sin", "sin"},
  {"arcsin", "asin", "asin"},
  {"arccos", "acos", "acos"},
  {"arctan", "atan", "atan"},
  {"arcsen", "asin", "asin"},
  {"arctg", "atan", "atan"},
  {"asin", "asin", "asin"},
  {"acos", "acos", "acos"},
  {"atan", "atan", "atan"},
  {"sinh", "sinh", "sinh"},
  {"cosh", "cosh", "cosh"},
  {"tanh", "tanh", "tanh"},
  {"senh", "sinh", "sinh"},
  {"arcsinh", "asinh", "asinh"},
  {"arccosh", "acosh", "acosh"},
  {"arctanh", "atanh", "atanh"},
  {"arsinh", "asinh", "asinh"},
  {"arcosh", "acosh", "acosh"},
  {"artanh", "atanh", "atanh"},
  {"asinh", "asinh", "asinh"},
  {"acosh", "acosh", "acosh"},
  {"atanh", "atanh", "atanh"},
  {"ln", "ln", "log"},
  {"log", "log", "log10"},
  {"exp", "exp", "exp"},
  {"det", "det", nullptr},
  {"arg", "arg", "phase"},
  {"Re", "re", nullptr},
  {"Im", "im", nullptr},
  {"sgn", "sign", nullptr},
  {"sign", "sign", nullptr},
  {"tr", "trace", nullptr},
  {"abs", "abs", "abs"},
  {"sqrt", "√", "sqrt"},
  {"floor", "floor", "floor"},
  {"ceil", "ceil", "ceil"},
};

// Functions that need all their arguments between parentheses
constexpr Name k_functionsOfSeveralVariables[] = {
  {"gcd", "gcd", nullptr},
  {"mcd", "gcd", nullptr},
  {"lcm", "lcm", nullptr},
  {"mcm", "lcm", nullptr},
  {"max", nullptr, "max"},
  {"min", nullptr, "min"},
};

/* The letters that both the font and the parser of the calculator know. In
 * Python, any name can be used. */
constexpr Name k_symbols[] = {
  {"pi", "π", "pi"},
  {"theta", "θ", "theta"},
  {"vartheta", "θ", "theta"},
  {"lambda", "λ", "lambda_"},
  {"mu", "μ", "mu"},
  {"sigma", "σ", "sigma"},
  {"Gamma", "Γ", "Gamma"},
  {"Delta", "Δ", "Delta"},
  {"Omega", "Ω", "Omega"},
  {"infty", "∞", "inf"},
  {"alpha", nullptr, "alpha"},
  {"beta", nullptr, "beta"},
  {"gamma", nullptr, "gamma"},
  {"delta", nullptr, "delta"},
  {"epsilon", nullptr, "epsilon"},
  {"varepsilon", nullptr, "epsilon"},
  {"omega", nullptr, "omega"},
  {"phi", nullptr, "phi"},
  {"varphi", nullptr, "phi"},
  {"rho", nullptr, "rho"},
  {"tau", nullptr, "tau"},
  {"psi", nullptr, "psi"},
  {"eta", nullptr, "eta"},
};

constexpr const char * k_products[] = {"cdot", "times", "ast"};
// They only change the look of what follows
constexpr const char * k_ignored[] = {",", ";", ":", "!", " ", "quad", "qquad", "displaystyle", "textstyle", "limits", "nolimits", "thinspace", "bigl", "bigr", "Bigl", "Bigr", "big", "Big", "bigg", "Bigg", "biggl", "biggr"};
constexpr const char * k_styles[] = {"mathrm", "mathbf", "mathit", "mathsf", "mathcal", "boldsymbol", "bm", "text", "textrm", "textit", "operatorname", "vec", "hat", "bar", "overline"};
constexpr const char * k_fractions[] = {"frac", "dfrac", "tfrac", "cfrac"};
constexpr const char * k_matrices[] = {"matrix", "pmatrix", "bmatrix", "Bmatrix", "vmatrix", "smallmatrix", "array"};
constexpr const char * k_plainEnvironments[] = {"equation", "equation*", "displaymath", "math"};

template <size_t N>
bool isOneOf(const string & name, const char * const (&names)[N]) {
  return std::any_of(names, names + N, [&](const char * n) { return name == n; });
}

template <size_t N>
const Name * find(const string & name, const Name (&names)[N]) {
  for (const Name & n : names) {
    if (name == n.latex) {
      return &n;
    }
  }
  return nullptr;
}

bool isLetter(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool isDigit(char c) {
  return c >= '0' && c <= '9';
}

string trimmed(const string & text) {
  size_t begin = text.find_first_not_of(" \t\r\n");
  if (begin == string::npos) {
    return "";
  }
  return text.substr(begin, text.find_last_not_of(" \t\r\n") + 1 - begin);
}

/* Remove what surrounds a formula in a document, the comments, and turn the
 * symbols that can be typed directly into commands. */

string cleaned(const char * latex) {
  constexpr const char * k_replacements[][2] = {
    {"−", "-"}, {"·", "\\cdot "}, {"×", "\\times "}, {"÷", "/"}, {"π", "\\pi "}, {"θ", "\\theta "},
    {"λ", "\\lambda "}, {"μ", "\\mu "}, {"σ", "\\sigma "}, {"∞", "\\infty "}, {"√", "\\sqrt "}, {"ℯ", "e "}, {"²", "^2 "}, {"³", "^3 "}, {"\u00A0", " "}
  };
  string result;
  for (const char * c = latex; *c != 0;) {
    if (*c == '\\' && c[1] != 0) {
      result.append(c, 2);
      c += 2;
      continue;
    }
    if (*c == '%') {
      while (*c != 0 && *c != '\n') {
        c++;
      }
      continue;
    }
    bool replaced = false;
    if (static_cast<unsigned char>(*c) >= 0x80) {
      for (const char * const * r : k_replacements) {
        if (strncmp(c, r[0], strlen(r[0])) == 0) {
          result += r[1];
          c += strlen(r[0]);
          replaced = true;
          break;
        }
      }
    }
    if (!replaced) {
      result += *c++;
    }
  }
  constexpr const char * k_delimiters[][2] = {{"$$", "$$"}, {"$", "$"}, {"\\[", "\\]"}, {"\\(", "\\)"}};
  result = trimmed(result);
  for (const char * const * d : k_delimiters) {
    size_t open = strlen(d[0]);
    size_t close = strlen(d[1]);
    if (result.size() >= open + close && result.compare(0, open, d[0]) == 0 && result.compare(result.size() - close, close, d[1]) == 0) {
      result = trimmed(result.substr(open, result.size() - open - close));
      break;
    }
  }
  // The punctuation of the sentence
  while (!result.empty() && (result.back() == '.' || result.back() == ',' || result.back() == ';')) {
    if (result.size() >= 2 && result[result.size() - 2] == '\\') {
      // It's a space
      break;
    }
    result.pop_back();
  }
  return trimmed(result);
}

/* Recursive descent parser. Once there is an error, every method returns
 * quickly because the text is considered finished. */

class Converter {
public:
  Converter(const string & text, LatexTarget target) : m_text(text), m_target(target) {}
  Piece convert();
  I18n::Message error() const { return m_error; }
  const string & unknownCommand() const { return m_unknownCommand; }
private:
  static constexpr int k_maxDepth = 40;

  // What ends an expression, besides a closing delimiter
  struct Scope {
    bool endsWithDifferential = false;
    bool endsWithBar = false;
  };

  class Nesting {
  public:
    Nesting(Converter * converter) : m_converter(converter) {
      if (++converter->m_depth > k_maxDepth) {
        converter->fail(I18n::Message::QRFormulaTooLong);
      }
    }
    ~Nesting() { m_converter->m_depth--; }
  private:
    Converter * m_converter;
  };

  bool isPython() const { return m_target == LatexTarget::Python; }

  // Errors
  Piece fail(I18n::Message message) {
    if (m_error == I18n::Message::Default) {
      m_error = message;
    }
    m_position = m_text.size();
    return Piece();
  }
  Piece refuse(const string & command) {
    if (m_error == I18n::Message::Default) {
      m_unknownCommand = command;
    }
    return fail(I18n::Message::QRUnknownCommand);
  }

  // Reading
  char current() const { return m_position < m_text.size() ? m_text[m_position] : 0; }
  void skipSpaces();
  bool pop(char c);
  bool popCommand(const char * name);
  string peekCommand(size_t * end = nullptr) const;
  string popRawGroup();
  string popDelimiter();
  size_t endOfDifferential() const;
  bool atEndOfExpression();

  // Grammar
  Piece expression(Scope scope);
  Piece sum();
  Piece product();
  Piece factor();
  Piece base();
  Piece command();
  Piece letter();
  Piece letterNamed(const string & name);
  Piece number();
  Piece group();
  Piece argument();
  Piece delimited(const string & opening);
  Piece withPostfixes(Piece piece);
  Piece fraction();
  Piece root();
  Piece functionNamed(const Name * name);
  Piece functionOfSeveralVariables(const Name * name);
  Piece functionArgument();
  Piece bigOperator(const string & name);
  Piece integral();
  Piece environment();
  Piece matrix(const string & name);
  string popBoundVariable();
  bool startsFactor();

  // Writing
  static Piece atom(const string & text) {
    Piece result;
    result.text = text;
    return result;
  }
  Piece parenthesized(const Piece & piece) const { return atom("(" + piece.text + ")"); }
  // Without visible parentheses in the calculator
  Piece grouped(const Piece & piece) const;
  Piece call(const char * name, const Piece & argument) const { return atom(string(name) + "(" + argument.text + ")"); }
  Piece divide(const Piece & numerator, const Piece & denominator) const;
  Piece raise(const Piece & base, const Piece & exponent) const;
  Piece multiply(const Piece & left, const Piece & right, bool isExplicit) const;

  string m_text;
  size_t m_position = 0;
  LatexTarget m_target;
  Scope m_scope;
  int m_depth = 0;
  string m_boundVariables; // By a sum or a product
  I18n::Message m_error = I18n::Message::Default;
  string m_unknownCommand;
};

/* Reading */

string Converter::peekCommand(size_t * end) const {
  if (current() != '\\') {
    return "";
  }
  size_t i = m_position + 1;
  if (i < m_text.size() && !isLetter(m_text[i])) {
    i++;
  } else {
    while (i < m_text.size() && isLetter(m_text[i])) {
      i++;
    }
  }
  if (end != nullptr) {
    *end = i;
  }
  return m_text.substr(m_position + 1, i - m_position - 1);
}

void Converter::skipSpaces() {
  while (true) {
    char c = current();
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '~') {
      m_position++;
      continue;
    }
    size_t end;
    string command = peekCommand(&end);
    if (!command.empty() && isOneOf(command, k_ignored)) {
      m_position = end;
      continue;
    }
    return;
  }
}

bool Converter::pop(char c) {
  skipSpaces();
  if (current() != c) {
    return false;
  }
  m_position++;
  return true;
}

bool Converter::popCommand(const char * name) {
  skipSpaces();
  size_t end;
  if (peekCommand(&end) != name) {
    return false;
  }
  m_position = end;
  return true;
}

string Converter::popRawGroup() {
  if (!pop('{')) {
    fail(I18n::Message::QRInvalidFormula);
    return "";
  }
  size_t begin = m_position;
  int depth = 1;
  for (; m_position < m_text.size(); m_position++) {
    char c = m_text[m_position];
    if (c == '\\') {
      m_position++;
    } else if (c == '{') {
      depth++;
    } else if (c == '}' && --depth == 0) {
      return m_text.substr(begin, m_position++ - begin);
    }
  }
  fail(I18n::Message::QRInvalidFormula);
  return "";
}

// What follows \left or \right
string Converter::popDelimiter() {
  skipSpaces();
  size_t end;
  string command = peekCommand(&end);
  if (!command.empty()) {
    m_position = end;
    return command == "lvert" || command == "rvert" || command == "vert" ? "|" : command;
  }
  if (current() == 0) {
    fail(I18n::Message::QRInvalidFormula);
    return "";
  }
  return string(1, m_text[m_position++]);
}

/* If the text continues with "dx", "\mathrm{d}x" or "\operatorname{d}\theta",
 * return where the variable begins. Otherwise return 0. */
size_t Converter::endOfDifferential() const {
  size_t i = m_position;
  if (current() == 'd') {
    i++;
  } else {
    size_t end;
    string command = peekCommand(&end);
    if (!isOneOf(command, k_styles) || m_text.compare(end, 3, "{d}") != 0) {
      return 0;
    }
    i = end + 3;
  }
  while (i < m_text.size() && m_text[i] == ' ') {
    i++;
  }
  if (i >= m_text.size()) {
    return 0;
  }
  if (isLetter(m_text[i])) {
    return i;
  }
  if (m_text[i] == '\\') {
    size_t j = i + 1;
    while (j < m_text.size() && isLetter(m_text[j])) {
      j++;
    }
    return find(m_text.substr(i + 1, j - i - 1), k_symbols) ? i : 0;
  }
  return 0;
}

bool Converter::atEndOfExpression() {
  skipSpaces();
  char c = current();
  if (c == 0 || c == '}' || c == ')' || c == ']' || c == ',' || c == ';' || c == '&') {
    return true;
  }
  if ((c == '|' && m_scope.endsWithBar) || (m_scope.endsWithDifferential && endOfDifferential() != 0)) {
    return true;
  }
  string command = peekCommand();
  return command == "right" || command == "rvert" || command == "rfloor" || command == "rceil" || command == "\\" || command == "end" || command == "}" || command == "cr"
    || (command == "vert" && m_scope.endsWithBar);
}

string Converter::popBoundVariable() {
  skipSpaces();
  Scope previousScope = m_scope;
  m_scope = Scope();
  Piece variable;
  if (isLetter(current())) {
    variable = atom(string(1, m_text[m_position++]));
  } else {
    size_t end;
    const Name * symbol = find(peekCommand(&end), k_symbols);
    const char * text = symbol == nullptr ? nullptr : (isPython() ? symbol->python : symbol->calculator);
    if (text == nullptr || strcmp(symbol->latex, "pi") == 0 || strcmp(symbol->latex, "infty") == 0) {
      fail(I18n::Message::QRInvalidFormula);
    } else {
      m_position = end;
      variable = atom(text);
    }
  }
  m_scope = previousScope;
  return variable.text;
}

/* Writing */

Piece Converter::grouped(const Piece & piece) const {
  if (piece.binding == Piece::Atom && !piece.isFraction) {
    return piece;
  }
  return isPython() ? parenthesized(piece) : atom("\x12" + piece.text + "\x13");
}

Piece Converter::divide(const Piece & numerator, const Piece & denominator) const {
  Piece result;
  result.text = grouped(numerator).text + "/" + grouped(denominator).text;
  if (isPython()) {
    result.binding = Piece::Product;
  } else {
    result.text = "\x12" + result.text + "\x13";
    result.isFraction = true;
  }
  return result;
}

Piece Converter::raise(const Piece & base, const Piece & exponent) const {
  Piece result;
  bool isSafe = base.binding == Piece::Atom && !base.isFraction;
  result.text = (isSafe ? base : parenthesized(base)).text + (isPython() ? "**" : "^") + grouped(exponent).text;
  result.binding = Piece::Power;
  return result;
}

Piece Converter::multiply(const Piece & left, const Piece & right, bool isExplicit) const {
  Piece result;
  string l = left.binding < Piece::Product ? parenthesized(left).text : left.text;
  string r = right.binding <= Piece::Product ? parenthesized(right).text : right.text;
  /* "2x" is easier to read than "2×x", but the digits of two numbers must not
   * be joined, and "0x" would begin a hexadecimal number. */
  bool canJoin = !isPython() && !isExplicit && left.isNumber && left.text != "0" && !isDigit(r[0]) && r[0] != '.';
  result.text = l + (canJoin ? "" : (isPython() ? "*" : "×")) + r;
  result.binding = Piece::Product;
  return result;
}

/* Grammar */

Piece Converter::convert() {
  /* "f(x)=..." defines a function: only what is on the right can be typed in
   * the calculator. */
  size_t end = 0;
  size_t i = 0;
  if (!m_text.empty() && isLetter(m_text[0])) {
    i = 1;
    while (i < m_text.size() && m_text[i] == ' ') {
      i++;
    }
    if (m_text.compare(i, 5, "\\left") == 0) {
      i += 5;
    }
    if (i < m_text.size() && m_text[i] == '(') {
      bool isDefinition = true;
      for (i++; i < m_text.size() && m_text[i] != ')'; i++) {
        char c = m_text[i];
        if (m_text.compare(i, 6, "\\right") == 0) {
          i += 5;
        } else if (!isLetter(c) && c != ',' && c != ' ' && c != '\\') {
          isDefinition = false;
        }
      }
      i++;
      while (i < m_text.size() && m_text[i] == ' ') {
        i++;
      }
      if (isDefinition && i < m_text.size() && m_text[i] == '=') {
        end = i + 1;
      }
    }
  }
  m_position = end;
  Piece result = expression(Scope());
  skipSpaces();
  if (m_error == I18n::Message::Default && m_position < m_text.size()) {
    string command = peekCommand();
    return command.empty() || command == "right" || command == "end" ? fail(I18n::Message::QRInvalidFormula) : refuse(command == "\\" ? "\\\\" : "\\" + command);
  }
  return result;
}

Piece Converter::expression(Scope scope) {
  Nesting nesting(this);
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  Scope previousScope = m_scope;
  m_scope = scope;
  Piece result = sum();
  while (!atEndOfExpression()) {
    const char * relation;
    if (pop('=')) {
      relation = isPython() ? "==" : "=";
    } else if (pop('<') || popCommand("lt")) {
      relation = "<";
    } else if (pop('>') || popCommand("gt")) {
      relation = ">";
    } else if (popCommand("le") || popCommand("leq") || popCommand("leqslant")) {
      relation = isPython() ? "<=" : "≤";
    } else if (popCommand("ge") || popCommand("geq") || popCommand("geqslant")) {
      relation = isPython() ? ">=" : "≥";
    } else {
      string command = peekCommand();
      result = command.empty() ? refuse(string(1, current())) : refuse("\\" + command);
      break;
    }
    result.text += relation + sum().text;
    result.binding = Piece::Relation;
    result.isNumber = false;
    result.isFraction = false;
  }
  m_scope = previousScope;
  return result;
}

Piece Converter::sum() {
  Piece result;
  if (pop('-')) {
    Piece term = product();
    result.text = "-" + term.text;
    result.binding = Piece::Sum;
  } else {
    pop('+');
    result = product();
  }
  while (true) {
    char sign;
    if (pop('+')) {
      sign = '+';
    } else if (pop('-')) {
      sign = '-';
    } else {
      return result;
    }
    Piece term = product();
    result.text += sign + term.text;
    result.binding = Piece::Sum;
    result.isNumber = false;
    result.isFraction = false;
  }
}

bool Converter::startsFactor() {
  if (atEndOfExpression()) {
    return false;
  }
  char c = current();
  if (c == '+' || c == '-' || c == '=' || c == '<' || c == '>' || c == '*' || c == '/' || c == ':') {
    return false;
  }
  if (c == '\\') {
    constexpr const char * k_operators[] = {"cdot", "times", "ast", "div", "le", "leq", "leqslant", "ge", "geq", "geqslant", "lt", "gt"};
    return !isOneOf(peekCommand(), k_operators);
  }
  return true;
}

Piece Converter::product() {
  Nesting nesting(this);
  Piece result = factor();
  while (m_error == I18n::Message::Default) {
    if (atEndOfExpression()) {
      break;
    }
    bool isProduct = pop('*');
    for (const char * name : k_products) {
      isProduct = isProduct || popCommand(name);
    }
    if (isProduct) {
      result = multiply(result, factor(), true);
    } else if (pop('/') || pop(':') || popCommand("div")) {
      Piece divisor = factor();
      result = divide(result, divisor);
    } else if (startsFactor()) {
      result = multiply(result, factor(), false);
    } else {
      break;
    }
  }
  return result;
}

Piece Converter::factor() {
  Nesting nesting(this);
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  if (atEndOfExpression()) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  if (pop('-')) {
    // As in "2\cdot -3"
    Piece result;
    result.text = "-" + factor().text;
    result.binding = Piece::Sum;
    return result;
  }
  return withPostfixes(base());
}

Piece Converter::withPostfixes(Piece piece) {
  while (m_error == I18n::Message::Default) {
    if (pop('^')) {
      skipSpaces();
      if (popCommand("circ") || (m_text.compare(m_position, 7, "{\\circ}") == 0 && (m_position += 7))) {
        // Degrees
        piece = isPython() ? call("radians", piece) : multiply(piece, divide(atom("π"), atom("180")), true);
        continue;
      }
      if (m_text.compare(m_position, 1, "T") == 0 || popCommand("top") || m_text.compare(m_position, 3, "{T}") == 0) {
        return refuse("^T");
      }
      piece = raise(piece, argument());
    } else if (pop('!')) {
      if (isPython()) {
        piece = call("factorial", piece);
      } else {
        piece = atom((piece.binding == Piece::Atom && !piece.isFraction ? piece : parenthesized(piece)).text + "!");
      }
    } else if (current() == '\'' || current() == '_') {
      return refuse(string(1, current()));
    } else {
      break;
    }
  }
  return piece;
}

Piece Converter::number() {
  Piece result;
  result.isNumber = true;
  bool hasPoint = false;
  while (true) {
    char c = current();
    if (isDigit(c)) {
      result.text += c;
      m_position++;
    } else if (!hasPoint && (c == '.' || m_text.compare(m_position, 3, "{,}") == 0)) {
      hasPoint = true;
      result.text += '.';
      m_position += c == '.' ? 1 : 3;
    } else {
      break;
    }
  }
  if (result.text == ".") {
    return fail(I18n::Message::QRInvalidFormula);
  }
  return result;
}

Piece Converter::letterNamed(const string & name) {
  string text = name;
  // A subscript is a part of the name
  if (pop('_')) {
    skipSpaces();
    string subscript;
    if (current() == '{') {
      subscript = popRawGroup();
    } else if (current() != 0) {
      subscript = string(1, m_text[m_position++]);
    }
    subscript = trimmed(subscript);
    if (subscript.empty() || !std::all_of(subscript.begin(), subscript.end(), [](char c) { return isLetter(c) || isDigit(c); })) {
      return refuse("_");
    }
    text += (isPython() ? "_" : "") + subscript;
  } else if (name == "e") {
    text = isPython() ? "e" : "ℯ";
  } else if (name == "i" && m_boundVariables.find('i') == string::npos) {
    text = isPython() ? "1j" : "𝐢";
  }
  Piece result = atom(text);
  skipSpaces();
  // The names that usually are those of functions
  bool isFunction = name == "f" || name == "g" || name == "h";
  if (isFunction && (current() == '(' || m_text.compare(m_position, 6, "\\left(") == 0)) {
    popCommand("left");
    pop('(');
    string arguments;
    do {
      arguments += (arguments.empty() ? "" : ",") + expression(Scope()).text;
    } while (pop(','));
    popCommand("right");
    if (!pop(')')) {
      return fail(I18n::Message::QRInvalidFormula);
    }
    result.text += "(" + arguments + ")";
  }
  return result;
}

Piece Converter::letter() {
  // The usual functions, in case the "\" is missing
  size_t end = m_position;
  while (end < m_text.size() && isLetter(m_text[end])) {
    end++;
  }
  string word = m_text.substr(m_position, end - m_position);
  if (end < m_text.size() && m_text[end] == '(' && word.size() > 1) {
    const Name * name = find(word, k_functions);
    if (name != nullptr) {
      m_position = end;
      return functionNamed(name);
    }
    name = find(word, k_functionsOfSeveralVariables);
    if (name != nullptr) {
      m_position = end;
      return functionOfSeveralVariables(name);
    }
  }
  return letterNamed(string(1, m_text[m_position++]));
}

Piece Converter::group() {
  // The opening brace has been read
  Piece result = expression(Scope());
  if (!pop('}')) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  return result;
}

// What follows \frac, \sqrt or ^: a group, or a single symbol
Piece Converter::argument() {
  Nesting nesting(this);
  if (pop('{')) {
    return group();
  }
  skipSpaces();
  if (isDigit(current())) {
    Piece result = atom(string(1, m_text[m_position++]));
    result.isNumber = true;
    return result;
  }
  if (atEndOfExpression() || !startsFactor()) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  if (isLetter(current())) {
    return letterNamed(string(1, m_text[m_position++]));
  }
  return base();
}

Piece Converter::delimited(const string & opening) {
  // The opening delimiter has been read, after \left or not
  const char * closing;
  const char * function = nullptr;
  Scope scope;
  if (opening == "(") {
    closing = ")";
  } else if (opening == "[" || opening == "lbrack") {
    closing = "]";
  } else if (opening == "{" || opening == "lbrace") {
    closing = "}";
  } else if (opening == "|") {
    closing = "|";
    function = "abs";
    scope.endsWithBar = true;
  } else if (opening == "lfloor") {
    closing = "rfloor";
    function = "floor";
  } else if (opening == "lceil") {
    closing = "rceil";
    function = "ceil";
  } else {
    return refuse(isLetter(opening[0]) || opening == "|" ? "\\" + opening : opening);
  }
  Piece content = expression(scope);
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  popCommand("right");
  string delimiter = popDelimiter();
  if (delimiter == "rbrack") {
    delimiter = "]";
  } else if (delimiter == "rbrace") {
    delimiter = "}";
  }
  if (delimiter != closing) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  return function != nullptr ? call(function, content) : parenthesized(content);
}

Piece Converter::base() {
  Nesting nesting(this);
  skipSpaces();
  char c = current();
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  if (isDigit(c) || c == '.') {
    return number();
  }
  if (isLetter(c)) {
    return letter();
  }
  if (c == '\\') {
    return command();
  }
  if (c == '{') {
    m_position++;
    return group();
  }
  if (c == '(' || c == '[' || c == '|') {
    m_position++;
    return delimited(string(1, c));
  }
  // Show a whole character
  size_t length = 1;
  while (m_position + length < m_text.size() && (m_text[m_position + length] & 0xC0) == 0x80) {
    length++;
  }
  return refuse(m_text.substr(m_position, length));
}

Piece Converter::command() {
  size_t end;
  string name = peekCommand(&end);
  size_t begin = m_position;
  m_position = end;
  if (name == "left") {
    return delimited(popDelimiter());
  }
  if (name == "{" || name == "lbrace" || name == "lbrack" || name == "lfloor" || name == "lceil") {
    return delimited(name);
  }
  if (name == "lvert" || name == "vert") {
    return delimited("|");
  }
  if (isOneOf(name, k_fractions)) {
    return fraction();
  }
  if (name == "sqrt") {
    return root();
  }
  if (name == "binom" || name == "dbinom" || name == "tbinom") {
    Piece n = argument();
    Piece k = argument();
    return isPython() ? refuse("\\" + name) : atom("binomial(" + n.text + "," + k.text + ")");
  }
  if (name == "sum" || name == "prod") {
    return bigOperator(name);
  }
  if (name == "int") {
    return integral();
  }
  if (name == "begin") {
    return environment();
  }
  const Name * symbol = find(name, k_symbols);
  if (symbol != nullptr) {
    const char * text = isPython() ? symbol->python : symbol->calculator;
    return text == nullptr ? refuse("\\" + name) : letterNamed(text);
  }
  const Name * function = find(name, k_functions);
  if (function != nullptr) {
    return functionNamed(function);
  }
  function = find(name, k_functionsOfSeveralVariables);
  if (function != nullptr) {
    return functionOfSeveralVariables(function);
  }
  if (isOneOf(name, k_styles)) {
    skipSpaces();
    if (current() != '{') {
      return argument();
    }
    string content = trimmed(popRawGroup());
    function = find(content, k_functions);
    if (function != nullptr) {
      return functionNamed(function);
    }
    function = find(content, k_functionsOfSeveralVariables);
    if (function != nullptr) {
      return functionOfSeveralVariables(function);
    }
    if (content.size() == 1 && isLetter(content[0])) {
      return letterNamed(content);
    }
    // Words, for instance
    return refuse(m_text.substr(begin, m_position - begin));
  }
  return refuse("\\" + name);
}

Piece Converter::fraction() {
  size_t begin = m_position;
  // A derivative, \frac{d}{dx} or \frac{d^2}{dx^2}
  skipSpaces();
  if (current() == '{') {
    auto withoutStyle = [](const string & group) {
      string result;
      for (size_t i = 0; i < group.size(); i++) {
        if (group.compare(i, 10, "\\mathrm{d}") == 0) {
          result += "d";
          i += 9;
        } else if (group.compare(i, 8, "\\partial") == 0) {
          result += "d";
          i += 7;
        } else if (group[i] != ' ' && group[i] != '{' && group[i] != '}') {
          result += group[i];
        }
      }
      return result;
    };
    string numerator = withoutStyle(popRawGroup());
    skipSpaces();
    string denominator = current() == '{' ? withoutStyle(popRawGroup()) : "";
    if (m_error == I18n::Message::Default && numerator[0] == 'd' && denominator[0] == 'd' && denominator.size() >= 2) {
      int order = 0;
      if (numerator == "d" && denominator.size() == 2) {
        order = 1;
      } else if (numerator.size() == 3 && numerator[1] == '^' && denominator.size() == 4 && denominator[2] == '^' && denominator[3] == numerator[2]) {
        order = numerator[2] - '0';
      }
      if (isPython() || order < 1 || order > 3 || !isLetter(denominator[1])) {
        // Such as \frac{dy}{dx}
        return refuse("\\frac{" + numerator + "}{" + denominator + "}");
      }
      string variable(1, denominator[1]);
      string text = product().text;
      for (int i = 0; i < order; i++) {
        text = "diff(" + text + "," + variable + "," + variable + ")";
      }
      return atom(text);
    }
    if (m_error != I18n::Message::Default) {
      return Piece();
    }
    m_position = begin;
  }
  Piece numerator = argument();
  Piece denominator = argument();
  return divide(numerator, denominator);
}

Piece Converter::root() {
  Piece index;
  if (pop('[')) {
    index = expression(Scope());
    if (!pop(']')) {
      return fail(I18n::Message::QRInvalidFormula);
    }
  }
  Piece content = argument();
  if (index.text.empty() || index.text == "2") {
    return call(isPython() ? "sqrt" : "√", content);
  }
  return isPython() ? raise(content, divide(atom("1"), index)) : atom("root(" + content.text + "," + index.text + ")");
}

// Either "(...)", or what is multiplied without a sign, such as 2x in \sin 2x
Piece Converter::functionArgument() {
  skipSpaces();
  if (current() == '(' || m_text.compare(m_position, 6, "\\left(") == 0) {
    popCommand("left");
    pop('(');
    Piece result = expression(Scope());
    popCommand("right");
    return pop(')') ? result : fail(I18n::Message::QRInvalidFormula);
  }
  if (pop('{')) {
    return group();
  }
  Piece result = factor();
  while (m_error == I18n::Message::Default && startsFactor()) {
    char c = current();
    string name = peekCommand();
    if (c == '(' || c == '[' || name == "left" || name == "sum" || name == "prod" || name == "int" || find(name, k_functions) != nullptr || find(name, k_functionsOfSeveralVariables) != nullptr || isOneOf(name, k_styles)) {
      break;
    }
    result = multiply(result, factor(), false);
  }
  return result;
}

Piece Converter::functionNamed(const Name * name) {
  const char * function = isPython() ? name->python : name->calculator;
  if (function == nullptr) {
    return refuse(string("\\") + name->latex);
  }
  bool isLogarithm = strcmp(name->latex, "log") == 0;
  Piece logarithmBase;
  Piece exponent;
  bool hasExponent = false;
  while (true) {
    if (isLogarithm && logarithmBase.text.empty() && pop('_')) {
      logarithmBase = argument();
    } else if (!hasExponent && pop('^')) {
      hasExponent = true;
      exponent = argument();
    } else {
      break;
    }
  }
  if (hasExponent && exponent.text == "-1") {
    // The inverse function, not the inverse of the value
    hasExponent = false;
    string inverse = string("arc") + name->latex;
    const Name * n = find(inverse, k_functions);
    if (n == nullptr) {
      return refuse(string("\\") + name->latex + "^{-1}");
    }
    function = isPython() ? n->python : n->calculator;
  }
  Piece argument = functionArgument();
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  Piece result;
  if (!logarithmBase.text.empty()) {
    result = atom(string("log(") + argument.text + "," + logarithmBase.text + ")");
  } else if (!isPython() && strcmp(name->latex, "exp") == 0) {
    result = raise(atom("ℯ"), argument);
  } else {
    result = call(function, argument);
  }
  return hasExponent ? raise(result, exponent) : result;
}

Piece Converter::functionOfSeveralVariables(const Name * name) {
  const char * function = isPython() ? name->python : name->calculator;
  if (function == nullptr) {
    return refuse(string("\\") + name->latex);
  }
  popCommand("left");
  if (!pop('(')) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  string arguments;
  do {
    arguments += (arguments.empty() ? "" : ",") + expression(Scope()).text;
  } while (pop(','));
  popCommand("right");
  return pop(')') ? atom(string(function) + "(" + arguments + ")") : fail(I18n::Message::QRInvalidFormula);
}

Piece Converter::bigOperator(const string & name) {
  string variable;
  Piece first, last;
  for (int i = 0; i < 2; i++) {
    if (pop('_')) {
      if (!pop('{')) {
        return fail(I18n::Message::QRNeedsLimits);
      }
      variable = popBoundVariable();
      if (!pop('=')) {
        return fail(I18n::Message::QRNeedsLimits);
      }
      first = group();
    } else if (pop('^')) {
      last = argument();
    }
  }
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  if (variable.empty() || last.text.empty()) {
    return fail(I18n::Message::QRNeedsLimits);
  }
  string previousVariables = m_boundVariables;
  m_boundVariables += variable;
  Piece term = product();
  m_boundVariables = previousVariables;
  if (isPython()) {
    if (name != "sum") {
      return refuse("\\" + name);
    }
    return atom("sum(" + term.text + " for " + variable + " in range(" + first.text + "," + last.text + "+1))");
  }
  return atom((name == "sum" ? "sum(" : "product(") + term.text + "," + variable + "," + first.text + "," + last.text + ")");
}

Piece Converter::integral() {
  if (isPython()) {
    return refuse("\\int");
  }
  Piece lower, upper;
  for (int i = 0; i < 2; i++) {
    if (pop('_')) {
      lower = argument();
    } else if (pop('^')) {
      upper = argument();
    }
  }
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  if (lower.text.empty() || upper.text.empty()) {
    return fail(I18n::Message::QRNeedsLimits);
  }
  Scope scope;
  scope.endsWithDifferential = true;
  skipSpaces();
  Piece integrand = endOfDifferential() != 0 ? atom("1") : expression(scope);
  if (m_error != I18n::Message::Default) {
    return Piece();
  }
  size_t variablePosition = endOfDifferential();
  if (variablePosition == 0) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  m_position = variablePosition;
  string variable = popBoundVariable();
  return atom("int(" + integrand.text + "," + variable + "," + lower.text + "," + upper.text + ")");
}

Piece Converter::environment() {
  string name = popRawGroup();
  if (isOneOf(name, k_matrices)) {
    return matrix(name);
  }
  if (!isOneOf(name, k_plainEnvironments)) {
    return refuse("\\begin{" + name + "}");
  }
  Piece result = expression(Scope());
  if (!popCommand("end") || popRawGroup() != name) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  return result;
}

Piece Converter::matrix(const string & name) {
  if (name == "array") {
    // The alignment of the columns
    popRawGroup();
  }
  string text = "[";
  string row;
  int numberOfColumns = 0;
  int column = 0;
  bool isFirstRow = true;
  while (m_error == I18n::Message::Default) {
    if (column == 0 && popCommand("end")) {
      // After a last "\\"
      break;
    }
    row += (column == 0 ? "[" : ",") + expression(Scope()).text;
    column++;
    if (pop('&')) {
      continue;
    }
    bool isLastRow = popCommand("end");
    if (!isLastRow && !popCommand("\\") && !popCommand("cr")) {
      return fail(I18n::Message::QRInvalidFormula);
    }
    if (isFirstRow) {
      numberOfColumns = column;
    } else if (column != numberOfColumns) {
      return fail(I18n::Message::QRInvalidFormula);
    }
    text += (isPython() && !isFirstRow ? "," : "") + row + "]";
    row.clear();
    column = 0;
    isFirstRow = false;
    if (isLastRow) {
      break;
    }
  }
  if (popRawGroup() != name || isFirstRow) {
    return fail(I18n::Message::QRInvalidFormula);
  }
  text += "]";
  if (name == "vmatrix") {
    return isPython() ? refuse("\\begin{vmatrix}") : atom("det(" + text + ")");
  }
  return atom(text);
}

}

I18n::Message ConvertLatex(const char * latex, LatexTarget target, char * buffer, size_t bufferSize, char * unknownCommand, size_t unknownCommandSize) {
  assert(bufferSize > 0);
  Converter converter(cleaned(latex), target);
  string result = converter.convert().text;
  I18n::Message error = converter.error();
  if (unknownCommand != nullptr) {
    strlcpy(unknownCommand, converter.unknownCommand().c_str(), unknownCommandSize);
  }
  if (error == I18n::Message::Default && result.size() >= bufferSize) {
    error = I18n::Message::QRFormulaTooLong;
  }
  strlcpy(buffer, error == I18n::Message::Default ? result.c_str() : "", bufferSize);
  return error;
}

}

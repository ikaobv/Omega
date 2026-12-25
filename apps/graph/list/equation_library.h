#ifndef GRAPH_LIST_EQUATION_LIBRARY_H
#define GRAPH_LIST_EQUATION_LIBRARY_H

#include <apps/i18n.h>

namespace Graph {

// The usual surfaces, for the user not to have to remember their equations

namespace EquationLibrary {

struct Equation {
  I18n::Message name;
  // Those that begin with "z=" become functions of x and y
  const char * text;
};

constexpr int k_numberOfEquations = 24;
const Equation * EquationAtIndex(int index);

}

}

#endif

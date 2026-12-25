#ifndef GRAPH_LIST_EQUATION_LIBRARY_H
#define GRAPH_LIST_EQUATION_LIBRARY_H

#include <apps/i18n.h>
#include <escher/toolbox_message_tree.h>

namespace Graph {

/* The usual surfaces, for the user not to have to remember their equations.
 * This is a section of the toolbox. The equations that begin with "z=" become
 * functions of x and y once entered. */

extern const ToolboxMessageTree EquationLibrary;

}

#endif

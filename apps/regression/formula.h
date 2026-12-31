#ifndef REGRESSION_FORMULA_H
#define REGRESSION_FORMULA_H

#include "model/model.h"
#include <stddef.h>

namespace Regression {

/* The equation of a regression as a formula in x that can be parsed. Return
 * false if a coefficient is undefined or if the buffer is too small. */
bool RegressionFormula(Model::Type model, const double * coefficients, char * buffer, size_t bufferSize);

}

#endif

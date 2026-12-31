#include "app.h"
#include "matrices_icon.h"
#include <apps/i18n.h>
#include <apps/saved_session.h>
#include <algorithm>
#include <cmath>

using namespace Shared;

namespace Matrices {

I18n::Message App::Descriptor::name() {
  return I18n::Message::MatricesApp;
}

I18n::Message App::Descriptor::upperName() {
  return I18n::Message::MatricesAppCapital;
}

App::Descriptor::ExaminationLevel App::Descriptor::examinationLevel() {
  return App::Descriptor::ExaminationLevel::Strict;
}

const Image * App::Descriptor::icon() {
  return ImageStore::MatricesIcon;
}

App * App::Snapshot::unpack(Container * container) {
  return new (container->currentAppBuffer()) App(this);
}

#if ION_SAVED_FILES
void App::Snapshot::save(SessionText * text) {
  text->line("matrix-operation").add(static_cast<int>(m_store.operation())).add(m_store.numberOfRows()).add(m_store.storedNumberOfColumns()).add(m_store.storedSecondNumberOfColumns());
  for (int second = 0; second < 2; second++) {
    for (int i = 0; i < MatrixStore::k_maxDimension; i++) {
      for (int j = 0; j < MatrixStore::NumberOfStoredColumns(second); j++) {
        const Value * value = m_store.storedValue(second, i, j);
        if (value->isZero()) {
          continue;
        }
        // An integer of a Value can be written exactly as a double
        text->line("matrix-value").add(second).add(i).add(j);
        text->add(value->isExact() ? static_cast<double>(value->numerator()) : value->approximation());
        text->add(static_cast<double>(value->denominator()));
      }
    }
  }
}

bool App::Snapshot::restore(SessionLine * line) {
  if (line->is("matrix-operation")) {
    int operation, rows, columns, secondColumns;
    if (!line->read(&operation, 0, MatrixStore::k_numberOfOperations - 1) || !line->read(&rows, 1, MatrixStore::k_maxDimension)
     || !line->read(&columns, 1, MatrixStore::k_maxDimension) || !line->read(&secondColumns, 1, MatrixStore::k_maxDimension)) {
      return false;
    }
    m_store.clear();
    m_store.setOperation(static_cast<MatrixStore::Operation>(operation));
    m_store.setNumberOfRows(rows);
    m_store.setNumberOfColumns(columns);
    m_store.setSecondNumberOfColumns(secondColumns);
    return true;
  }
  int second, i, j;
  double numerator, denominator;
  constexpr double k_limit = 1e15;
  if (!line->is("matrix-value") || !line->read(&second, 0, 1) || !line->read(&i, 0, MatrixStore::k_maxDimension - 1)
   || !line->read(&j, 0, MatrixStore::NumberOfStoredColumns(second) - 1) || !line->read(&numerator) || !line->read(&denominator)
   || denominator < 0.0 || denominator > k_limit || (denominator > 0.0 && std::fabs(numerator) > k_limit)) {
    return false;
  }
  *m_store.storedValue(second, i, j) = denominator == 0.0 ? Value::Approximation(numerator) : Value::Fraction(static_cast<int64_t>(numerator), std::max<int64_t>(1, denominator));
  return true;
}
#endif

App::Descriptor * App::Snapshot::descriptor() {
  static Descriptor descriptor;
  return &descriptor;
}

void App::Snapshot::reset() {
  m_store.reset();
  setActiveTab(0);
}

App::App(Snapshot * snapshot) :
  TextFieldDelegateApp(snapshot, &m_tabViewController),
  m_solution(),
  m_dataController(&m_dataHeader, this, snapshot->store(), &m_dataHeader),
  m_dataHeader(&m_dataStackViewController, &m_dataController, &m_dataController),
  m_dataStackViewController(&m_tabViewController, &m_dataHeader),
  m_resultController(&m_tabViewController, SolutionController::Content::Result, snapshot->store(), &m_solution),
  m_stepsController(&m_tabViewController, SolutionController::Content::Steps, snapshot->store(), &m_solution),
  m_tabViewController(&m_modalViewController, snapshot, &m_dataStackViewController, &m_resultController, &m_stepsController)
{
}

}

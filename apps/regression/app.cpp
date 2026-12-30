#include "app.h"
#include "regression_icon.h"
#include "../apps_container.h"
#include <apps/i18n.h>
#include <apps/saved_session.h>

using namespace Shared;

namespace Regression {

I18n::Message App::Descriptor::name() {
  return I18n::Message::RegressionApp;
}

I18n::Message App::Descriptor::upperName() {
  return I18n::Message::RegressionAppCapital;
}

App::Descriptor::ExaminationLevel App::Descriptor::examinationLevel() {
  return App::Descriptor::ExaminationLevel::Strict;
}

const Image * App::Descriptor::icon() {
  return ImageStore::RegressionIcon;
}

App::Snapshot::Snapshot() :
  m_store(),
  m_cursor(),
  m_graphSelectedDotIndex(-1),
  m_rangeVersion(0),
  m_selectedSeriesIndex(-1)
{
}

App * App::Snapshot::unpack(Container * container) {
  return new (container->currentAppBuffer()) App(this, static_cast<AppsContainer *>(container)->globalContext());
}

void App::Snapshot::reset() {
  m_store.reset();
  m_rangeVersion = 0;
#if REGRESSION_SURFACES
  m_spaceStore.reset();
  m_spaceCamera = Graph::SurfaceCamera();
#endif
  setActiveTab(0);
}

#if ION_SAVED_FILES
void App::Snapshot::save(SessionText * text) {
  for (int i = 0; i < Store::k_numberOfSeries; i++) {
    text->addSeries("regression", &m_store, i);
    if (m_store.seriesRegressionType(i) != Model::Type::Linear) {
      text->line("regression-model").add(i).add(static_cast<int>(m_store.seriesRegressionType(i)));
    }
  }
#if REGRESSION_SURFACES
  int numberOfPoints = m_spaceStore.numberOfPoints();
  if (numberOfPoints > 0 || m_spaceStore.model() != SpaceStore::Model::Plane) {
    text->line("regression-3d").add(static_cast<int>(m_spaceStore.model())).add(numberOfPoints);
    for (int j = 0; j < numberOfPoints; j++) {
      for (int i = 0; i < SpaceStore::k_numberOfColumns; i++) {
        text->add(m_spaceStore.get(i, j));
      }
    }
  }
#endif
}

bool App::Snapshot::restore(SessionLine * line) {
  int series;
  if (line->is("regression")) {
    return line->read(&series, 0, Store::k_numberOfSeries - 1) && line->readSeries(&m_store, series);
  }
  int model;
  if (line->is("regression-model") && line->read(&series, 0, Store::k_numberOfSeries - 1) && line->read(&model, 0, Model::k_numberOfModels - 1)) {
    m_store.setSeriesRegressionType(series, static_cast<Model::Type>(model));
    return true;
  }
#if REGRESSION_SURFACES
  int numberOfPoints;
  if (line->is("regression-3d") && line->read(&model, 0, SpaceStore::k_numberOfModels - 1) && line->read(&numberOfPoints, 0, SpaceStore::k_maxNumberOfPoints)) {
    m_spaceStore.reset();
    m_spaceStore.setModel(static_cast<SpaceStore::Model>(model));
    for (int j = 0; j < numberOfPoints; j++) {
      for (int i = 0; i < SpaceStore::k_numberOfColumns; i++) {
        double value;
        if (!line->read(&value)) {
          m_spaceStore.reset();
          return false;
        }
        m_spaceStore.set(value, i, j);
      }
    }
    return true;
  }
#endif
  return false;
}
#endif

App::Descriptor * App::Snapshot::descriptor() {
  static Descriptor descriptor;
  return &descriptor;
}

void App::Snapshot::tidy() {
  m_store.setDelegate(nullptr);
  m_store.tidy();
}

App::App(Snapshot * snapshot, Poincare::Context * parentContext) :
  TextFieldDelegateApp(snapshot, &m_tabViewController),
  m_calculationController(&m_calculationAlternateEmptyViewController, &m_calculationHeader, snapshot->store()),
  m_calculationAlternateEmptyViewController(&m_calculationHeader, &m_calculationController, &m_calculationController),
  m_calculationHeader(&m_tabViewController, &m_calculationAlternateEmptyViewController, &m_calculationController),
  m_graphController(&m_graphAlternateEmptyViewController, this, &m_graphHeader, snapshot->store(), snapshot->cursor(), snapshot->rangeVersion(), snapshot->graphSelectedDotIndex(), snapshot->selectedSeriesIndex()),
  m_graphAlternateEmptyViewController(&m_graphHeader, &m_graphController, &m_graphController),
  m_graphHeader(&m_graphStackViewController, &m_graphAlternateEmptyViewController, &m_graphController),
  m_graphStackViewController(&m_tabViewController, &m_graphHeader),
  m_storeController(&m_storeHeader, this, snapshot->store(), &m_storeHeader, parentContext),
  m_storeHeader(&m_storeStackViewController, &m_storeController, &m_storeController),
  m_storeStackViewController(&m_tabViewController, &m_storeHeader),
#if REGRESSION_SURFACES
  m_spaceDataController(&m_spaceHeader, this, snapshot->spaceStore(), snapshot->spaceCamera(), &m_spaceHeader),
  m_spaceHeader(&m_spaceStackViewController, &m_spaceDataController, &m_spaceDataController),
  m_spaceStackViewController(&m_tabViewController, &m_spaceHeader),
  m_tabViewController(&m_modalViewController, snapshot, &m_storeStackViewController, &m_graphStackViewController, &m_calculationHeader, &m_spaceStackViewController),
#else
  m_tabViewController(&m_modalViewController, snapshot, &m_storeStackViewController, &m_graphStackViewController, &m_calculationHeader),
#endif
  m_regressionController(nullptr, snapshot->store())
{
}

#if REGRESSION_SURFACES
bool App::processEvent(Ion::Events::Event event) {
  if (event == Ion::Events::AnalogInput) {
    return m_spaceDataController.handleAnalogInput();
  }
  return TextFieldDelegateApp::processEvent(event);
}
#endif


}

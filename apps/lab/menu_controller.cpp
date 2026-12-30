#include "menu_controller.h"
#include <assert.h>

namespace Lab {

MenuController::MenuController(Responder * parentResponder) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this)
{
}

void MenuController::viewWillAppear() {
  ViewController::viewWillAppear();
  if (selectedRow() < 0) {
    selectCellAtLocation(0, 0);
  }
  m_selectableTableView.reloadData(false);
}

void MenuController::didBecomeFirstResponder() {
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool MenuController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::OK || event == Ion::Events::EXE || event == Ion::Events::Right) {
    open(selectedRow());
    return true;
  }
  return false;
}

void MenuController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  MessageTableCellWithMessage * myCell = static_cast<MessageTableCellWithMessage *>(cell);
  myCell->setMessage(name(index));
  myCell->setAccessoryMessage(summary(index));
}

ToolListController::ToolListController(Responder * parentResponder, Settings * settings, SettingsController * settingsController) :
  MenuController(parentResponder),
  m_settings(settings),
  m_settingsController(settingsController),
  m_section(0)
{
}

void ToolListController::setSection(int section) {
  assert(FirstToolOfSection(section + 1) - FirstToolOfSection(section) <= k_maxNumberOfRows);
  if (section != m_section) {
    m_section = section;
    selectCellAtLocation(0, 0);
  }
}

const char * ToolListController::title() {
  return I18n::translate(SectionListController::SectionName(m_section));
}

void ToolListController::open(int index) {
  int tool = FirstToolOfSection(m_section) + index;
  m_settingsController->setTool(tool, m_settings + tool);
  stackController()->push(m_settingsController);
}

SectionListController::SectionListController(Responder * parentResponder, ToolListController * toolListController) :
  MenuController(parentResponder),
  m_toolListController(toolListController)
{
}

I18n::Message SectionListController::SectionName(int section) {
  constexpr I18n::Message names[k_numberOfSections] = {I18n::Message::LabCalculus, I18n::Message::LabDynamics, I18n::Message::LabTopology};
  return names[section];
}

I18n::Message SectionListController::summary(int index) const {
  constexpr I18n::Message summaries[k_numberOfSections] = {I18n::Message::LabCalculusSummary, I18n::Message::LabDynamicsSummary, I18n::Message::LabTopologySummary};
  return summaries[index];
}

void SectionListController::open(int index) {
  m_toolListController->setSection(index);
  stackController()->push(m_toolListController);
}

}

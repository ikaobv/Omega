#ifndef LAB_MENU_CONTROLLER_H
#define LAB_MENU_CONTROLLER_H

#include "settings_controller.h"
#include "tool.h"
#include <escher.h>

namespace Lab {

// A list of names, each with a description. OK or Right opens an item.

class MenuController : public ViewController, public SimpleListViewDataSource, public SelectableTableViewDataSource {
public:
  MenuController(Responder * parentResponder);
  View * view() override { return &m_selectableTableView; }
  void viewWillAppear() override;
  void didBecomeFirstResponder() override;
  bool handleEvent(Ion::Events::Event event) override;
  KDCoordinate cellHeight() override { return 40; }
  HighlightCell * reusableCell(int index) override { return m_cells + index; }
  int reusableCellCount() const override { return k_maxNumberOfRows; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
protected:
  static constexpr int k_maxNumberOfRows = 8;
  StackViewController * stackController() const { return static_cast<StackViewController *>(parentResponder()); }
private:
  virtual I18n::Message name(int index) const = 0;
  virtual I18n::Message summary(int index) const = 0;
  virtual void open(int index) = 0;
  SelectableTableView m_selectableTableView;
  MessageTableCellWithMessage m_cells[k_maxNumberOfRows];
};

class ToolListController : public MenuController {
public:
  // settings is the array of the settings of all the tools
  ToolListController(Responder * parentResponder, Settings * settings, SettingsController * settingsController);
  void setSection(int section);
  const char * title() override;
  TELEMETRY_ID("LabTools");
  int numberOfRows() const override { return FirstToolOfSection(m_section + 1) - FirstToolOfSection(m_section); }
private:
  I18n::Message name(int index) const override { return Tools[FirstToolOfSection(m_section) + index].name; }
  I18n::Message summary(int index) const override { return Tools[FirstToolOfSection(m_section) + index].summary; }
  void open(int index) override;
  Settings * m_settings;
  SettingsController * m_settingsController;
  int m_section;
};

class SectionListController : public MenuController {
public:
  SectionListController(Responder * parentResponder, ToolListController * toolListController);
  const char * title() override { return nullptr; }
  TELEMETRY_ID("LabSections");
  int numberOfRows() const override { return k_numberOfSections; }
  static I18n::Message SectionName(int section);
private:
  I18n::Message name(int index) const override { return SectionName(index); }
  I18n::Message summary(int index) const override;
  void open(int index) override;
  ToolListController * m_toolListController;
};

}

#endif

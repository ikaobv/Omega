#ifndef LAB_SETTINGS_CONTROLLER_H
#define LAB_SETTINGS_CONTROLLER_H

#include "scene_controller.h"
#include "tool.h"
#include <apps/shared/parameter_text_field_delegate.h>
#include <escher.h>

namespace Lab {

/* A row with a label and a value, which is either typed or chosen with the left
 * and right arrows. */

class SettingCell : public Responder, public HighlightCell {
public:
  SettingCell();
  void setDelegates(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, TextFieldDelegate * textFieldDelegate);
  void setLabel(const char * label);
  void setEditableValue(const char * value);
  void setChoice(const char * choice);
  bool isEditing() const { return m_textField.isEditing(); }
  // HighlightCell
  void setHighlighted(bool highlight) override;
  void reloadCell() override { markRectAsDirty(bounds()); HighlightCell::reloadCell(); }
  Responder * responder() override { return m_isEditable ? this : nullptr; }
  // Responder
  void didBecomeFirstResponder() override;
  // View
  void drawRect(KDContext * ctx, KDRect rect) const override;
private:
  static constexpr KDCoordinate k_margin = 10;
  int numberOfSubviews() const override { return m_isEditable; }
  View * subviewAtIndex(int index) override { return &m_textField; }
  void layoutSubviews(bool force = false) override;
  KDColor backgroundColor() const;
  Text m_label;
  Text m_choice;
  char m_textBuffer[Settings::k_textSize];
  TextField m_textField;
  bool m_isEditable;
};

/* The settings of a tool. The first row displays the scene, the second one
 * chooses an example. */

class SettingsController : public ViewController, public SimpleListViewDataSource, public SelectableTableViewDataSource, public Shared::ParameterTextFieldDelegate {
public:
  SettingsController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, SceneController * sceneController);
  void setTool(int tool, Settings * settings);
  CodePoint variable() const;
  // ViewController
  const char * title() override { return I18n::translate(description()->name); }
  View * view() override { return &m_selectableTableView; }
  void viewWillAppear() override;
  TELEMETRY_ID("LabSettings");
  // Responder
  void didBecomeFirstResponder() override;
  bool handleEvent(Ion::Events::Event event) override;
  // SimpleListViewDataSource
  int numberOfRows() const override;
  KDCoordinate cellHeight() override { return Metric::ParameterCellHeight; }
  HighlightCell * reusableCell(int index) override { return m_cells + index; }
  int reusableCellCount() const override { return k_maxNumberOfRows; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
  // TextFieldDelegate
  bool textFieldShouldFinishEditing(TextField * textField, Ion::Events::Event event) override;
  bool textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) override;
private:
  static constexpr int k_maxNumberOfRows = 2 + Settings::k_maxNumberOfTexts + Settings::k_maxNumberOfValues;
  enum class RowType {
    Open,
    Example,
    Text,
    Value
  };
  struct Row {
    RowType type;
    int index; // Of the text or of the value
  };
  Row row(int index) const;
  const ToolDescription * description() const { return Tools + m_tool; }
  // Return false if the row has nothing to choose
  bool change(int row, int direction);
  void open();
  SelectableTableView m_selectableTableView;
  SettingCell m_cells[k_maxNumberOfRows];
  SceneController * m_sceneController;
  Settings * m_settings;
  int m_tool;
};

}

#endif

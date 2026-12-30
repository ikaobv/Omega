#include "settings_controller.h"
#include "app.h"
#include <apps/constant.h>
#include <algorithm>
#include <assert.h>
#include <string.h>

using namespace Poincare;

namespace Lab {

SettingCell::SettingCell() :
  Responder(nullptr),
  HighlightCell(),
  m_textBuffer{},
  m_textField(this, m_textBuffer, Settings::k_textSize, Settings::k_textSize, nullptr, nullptr, KDFont::LargeFont, 1.0f, 0.5f),
  m_isEditable(false)
{
}

void SettingCell::setDelegates(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, TextFieldDelegate * textFieldDelegate) {
  setParentResponder(parentResponder);
  m_textField.setDelegates(inputEventHandlerDelegate, textFieldDelegate);
}

void SettingCell::setLabel(const char * label) {
  m_label.clear();
  m_label.add(label);
  markRectAsDirty(bounds());
}

void SettingCell::setEditableValue(const char * value) {
  m_isEditable = true;
  m_textField.setText(value);
  layoutSubviews();
}

void SettingCell::setChoice(const char * choice) {
  m_isEditable = false;
  m_choice.clear();
  m_choice.add(choice);
  markRectAsDirty(bounds());
}

KDColor SettingCell::backgroundColor() const {
  return isHighlighted() ? Palette::ListCellBackgroundSelected : Palette::ListCellBackground;
}

void SettingCell::setHighlighted(bool highlight) {
  HighlightCell::setHighlighted(highlight);
  m_textField.setBackgroundColor(backgroundColor());
  markRectAsDirty(bounds());
}

void SettingCell::didBecomeFirstResponder() {
  if (m_isEditable) {
    Container::activeApp()->setFirstResponder(&m_textField);
  }
}

void SettingCell::layoutSubviews(bool force) {
  if (!m_isEditable) {
    return;
  }
  KDCoordinate left = 2 * k_margin + KDFont::LargeFont->stringSize(m_label.text()).width();
  KDCoordinate width = std::max(0, bounds().width() - left - k_margin);
  m_textField.setFrame(KDRect(left, 1, width, bounds().height() - 2), force);
}

void SettingCell::drawRect(KDContext * ctx, KDRect rect) const {
  KDRect b = bounds();
  ctx->fillRect(b, backgroundColor());
  ctx->strokeRect(b, Palette::ListCellBorder);
  const KDFont * font = KDFont::LargeFont;
  KDCoordinate y = (b.height() - font->glyphSize().height()) / 2;
  ctx->drawString(m_label.text(), KDPoint(k_margin, y), font, Palette::PrimaryText, backgroundColor());
  if (!m_isEditable) {
    ctx->drawString(m_choice.text(), KDPoint(b.width() - k_margin - font->stringSize(m_choice.text()).width(), y), font, Palette::SecondaryText, backgroundColor());
  }
}

SettingsController::SettingsController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, SceneController * sceneController) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this),
  m_sceneController(sceneController),
  m_settings(nullptr),
  m_tool(0)
{
  m_selectableTableView.setVerticalCellOverlap(1);
  for (SettingCell & cell : m_cells) {
    cell.setDelegates(&m_selectableTableView, inputEventHandlerDelegate, this);
  }
}

void SettingsController::setTool(int tool, Settings * settings) {
  m_tool = tool;
  m_settings = settings;
  selectCellAtLocation(0, 0);
}

CodePoint SettingsController::variable() const {
  Row r = row(std::max(0, const_cast<SettingsController *>(this)->selectedRow()));
  return r.type == RowType::Text ? CodePoint(description()->texts[r.index].variables[0]) : CodePoint('x');
}

void SettingsController::viewWillAppear() {
  ViewController::viewWillAppear();
  m_selectableTableView.reloadData(false);
}

void SettingsController::didBecomeFirstResponder() {
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

SettingsController::Row SettingsController::row(int index) const {
  if (index < 2) {
    return {index == 0 ? RowType::Open : RowType::Example, 0};
  }
  index -= 2;
  for (int i = 0; i < description()->numberOfTexts; i++) {
    if (description()->isTextUsed(m_settings, i) && index-- == 0) {
      return {RowType::Text, i};
    }
  }
  for (int i = 0; i < description()->numberOfValues; i++) {
    if (description()->isValueUsed(m_settings, i) && index-- == 0) {
      return {RowType::Value, i};
    }
  }
  return {RowType::Open, 0};
}

int SettingsController::numberOfRows() const {
  if (m_settings == nullptr) {
    return 0;
  }
  int result = 2;
  for (int i = 0; i < description()->numberOfTexts; i++) {
    result += description()->isTextUsed(m_settings, i);
  }
  for (int i = 0; i < description()->numberOfValues; i++) {
    result += description()->isValueUsed(m_settings, i);
  }
  return result;
}

void SettingsController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  SettingCell * myCell = static_cast<SettingCell *>(cell);
  if (myCell->isEditing()) {
    return;
  }
  Row r = row(index);
  Text text;
  switch (r.type) {
    case RowType::Open:
      myCell->setLabel(I18n::translate(I18n::Message::LabShow));
      myCell->setChoice(">");
      return;
    case RowType::Example:
      myCell->setLabel(I18n::translate(I18n::Message::LabExample));
      text.add("< ");
      if (m_settings->example == Settings::k_noExample) {
        text.add(I18n::Message::LabCustom);
      } else if (description()->examples[m_settings->example].name != nullptr) {
        text.add(description()->examples[m_settings->example].name);
      } else {
        text.add(m_settings->example + 1).add("/").add(description()->numberOfExamples);
      }
      text.add(" >");
      myCell->setChoice(text.text());
      return;
    case RowType::Text:
      text.add(description()->texts[r.index].label).add("=");
      myCell->setLabel(text.text());
      myCell->setEditableValue(m_settings->texts[r.index]);
      return;
    default:
    {
      const ValueDescription & value = description()->values[r.index];
      myCell->setLabel(I18n::translate(value.name));
      if (value.isChoice()) {
        text.add("< ").add(value.choices[m_settings->choice(r.index)]).add(" >");
        myCell->setChoice(text.text());
      } else {
        text.add(m_settings->values[r.index]);
        myCell->setEditableValue(text.text());
      }
    }
  }
}

bool SettingsController::change(int index, int direction) {
  Row r = row(index);
  if (r.type == RowType::Example) {
    int n = description()->numberOfExamples;
    int example = m_settings->example == Settings::k_noExample ? 0 : (m_settings->example + direction + n) % n;
    description()->applyExample(m_settings, example);
  } else if (r.type == RowType::Value) {
    m_sceneController->changeValue(description(), m_settings, r.index, direction);
  } else {
    return false;
  }
  // The number of rows depends on the settings
  m_selectableTableView.reloadData();
  return true;
}

void SettingsController::open() {
  m_sceneController->setTool(m_tool, m_settings);
  static_cast<StackViewController *>(parentResponder())->push(m_sceneController);
}

bool SettingsController::handleEvent(Ion::Events::Event event) {
  int index = selectedRow();
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    if (row(index).type == RowType::Open) {
      open();
      return true;
    }
    return change(index, 1);
  }
  if (event == Ion::Events::Right && row(index).type == RowType::Open) {
    open();
    return true;
  }
  if (event == Ion::Events::Left || event == Ion::Events::Right) {
    return change(index, event == Ion::Events::Right ? 1 : -1);
  }
  return false;
}

bool SettingsController::textFieldShouldFinishEditing(TextField * textField, Ion::Events::Event event) {
  return (event == Ion::Events::Down && selectedRow() < numberOfRows() - 1)
    || (event == Ion::Events::Up && selectedRow() > 0)
    || TextFieldDelegate::textFieldShouldFinishEditing(textField, event);
}

bool SettingsController::textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) {
  Row r = row(selectedRow());
  if (r.type == RowType::Text) {
    Formula formula;
    if (!formula.parse(text, description()->texts[r.index].variables, textFieldDelegateApp()->localContext())) {
      Container::activeApp()->displayWarning(I18n::Message::LabNotSupported1, I18n::Message::LabNotSupported2);
      return false;
    }
    strlcpy(m_settings->texts[r.index], text, Settings::k_textSize);
  } else {
    assert(r.type == RowType::Value);
    float value;
    if (textFieldDelegateApp()->hasUndefinedValue(text, value)) {
      return false;
    }
    const ValueDescription & d = description()->values[r.index];
    // The tools only use the integer part of what is counted
    m_settings->values[r.index] = clamp(d.step == 1.0f ? std::round(value) : value, d.minimum, d.maximum);
  }
  m_settings->example = Settings::k_noExample;
  m_selectableTableView.reloadData();
  if (event == Ion::Events::EXE || event == Ion::Events::OK) {
    m_selectableTableView.selectCellAtLocation(0, std::min(selectedRow() + 1, numberOfRows() - 1));
  } else {
    m_selectableTableView.handleEvent(event);
  }
  return true;
}

}

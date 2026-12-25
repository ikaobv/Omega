#ifndef APPS_MATH_TOOLBOX_H
#define APPS_MATH_TOOLBOX_H

#include <escher.h>
#include <apps/i18n.h>

class MathToolbox : public Toolbox {
public:
  MathToolbox();
  const ToolboxMessageTree * rootModel() const override;
#if GRAPH_SURFACES
  /* The toolbox has a section with the equations of the usual surfaces if there
   * is a controller to receive them. They replace what is being edited, as an
   * equation makes no sense inside another expression. */
  void setEquationReceiver(InputViewController * receiver) { m_equationReceiver = receiver; }
#endif
protected:
  bool selectLeaf(int selectedRow) override;
  MessageTableCellWithMessage * leafCellAtIndex(int index) override;
  MessageTableCellWithChevron* nodeCellAtIndex(int index) override;
  int maxNumberOfDisplayedRows() override;
  constexpr static int k_maxNumberOfDisplayedRows = 6; // = 240/40
private:
  int indexAfterFork() const override;

  MessageTableCellWithMessage m_leafCells[k_maxNumberOfDisplayedRows];
  MessageTableCellWithChevron m_nodeCells[k_maxNumberOfDisplayedRows];
#if GRAPH_SURFACES
  InputViewController * m_equationReceiver;
#endif
};

#endif

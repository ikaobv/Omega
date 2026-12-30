#ifndef APPS_MATH_TOOLBOX_H
#define APPS_MATH_TOOLBOX_H

#include <escher.h>
#include <apps/i18n.h>

class MathToolbox : public Toolbox {
public:
  MathToolbox();
  const ToolboxMessageTree * rootModel() const override;
#if GRAPH_SURFACES
  /* The toolbox has sections with the usual curves and surfaces if there is a
   * delegate to receive them. */
  class LibraryDelegate {
  public:
    // Return false if the section does not belong to the library
    virtual bool didSelectInLibrary(const ToolboxMessageTree * section, const char * text) = 0;
  };
  void setLibraryDelegate(LibraryDelegate * delegate) { m_libraryDelegate = delegate; }
#endif
protected:
#if ION_TOUCH_KEYBOARD || ION_QR_SCANNER
  bool handleEventForRow(Ion::Events::Event event, int selectedRow) override;
#endif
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
  LibraryDelegate * m_libraryDelegate;
#endif
};

#endif

#include "solution_controller.h"
#include <algorithm>

namespace Matrices {

SolutionController::SolutionController(Responder * parentResponder, Content content, const MatrixStore * store, Solution * solution) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this),
  m_store(store),
  m_solution(solution),
  m_rowHeights{},
  m_numberOfRows(0),
  m_contentWidth(0),
  m_offset(0),
  m_content(content)
{
  m_selectableTableView.setMargins(0);
  m_selectableTableView.setVerticalCellOverlap(0);
}

void SolutionController::setItem(int index, SolutionItem * item) const {
  if (m_content == Content::Result) {
    SolutionText::SetResult(m_solution, index, item);
  } else {
    SolutionText::SetStep(m_solution, index, item);
  }
}

void SolutionController::viewWillAppear() {
  ViewController::viewWillAppear();
  m_solution->compute(m_store);
  m_numberOfRows = m_content == Content::Result ? SolutionText::NumberOfResults(m_solution) : SolutionText::NumberOfSteps(m_solution);
  assert(m_numberOfRows <= k_maxNumberOfRows);
  m_contentWidth = 0;
  m_offset = 0;
  // The first cell is not displayed yet
  SolutionItem * item = m_cells[0].item();
  for (int i = 0; i < m_numberOfRows; i++) {
    setItem(i, item);
    KDSize size = SolutionCell::ContentSize(item);
    m_rowHeights[i] = size.height();
    assert(m_rowHeights[i] >= k_minimalRowHeight);
    m_contentWidth = std::max<int>(m_contentWidth, size.width());
  }
  m_selectableTableView.setContentOffset(KDPointZero, true);
  selectRow(-1);
  m_selectableTableView.reloadData(false);
}

void SolutionController::didBecomeFirstResponder() {
  if (selectedRow() < 0) {
    selectCellAtLocation(0, 0);
  }
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

void SolutionController::willExitResponderChain(Responder * nextFirstResponder) {
  if (nextFirstResponder == parentResponder()) {
    m_selectableTableView.deselectTable();
    m_selectableTableView.scrollToCell(0, 0);
  }
}

bool SolutionController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Up) {
    Container::activeApp()->setFirstResponder(parentResponder());
    return true;
  }
  if (event == Ion::Events::Left || event == Ion::Events::Right) {
    int maxOffset = std::max(0, m_contentWidth - m_selectableTableView.bounds().width());
    int offset = std::max(0, std::min(maxOffset, m_offset + (event == Ion::Events::Right ? k_scrollStep : -k_scrollStep)));
    if (offset != m_offset) {
      m_offset = offset;
      m_selectableTableView.reloadData(false);
    }
    return true;
  }
  return false;
}

void SolutionController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  SolutionCell * solutionCell = static_cast<SolutionCell *>(cell);
  setItem(index, solutionCell->item());
  solutionCell->setOffset(m_offset);
  solutionCell->setHighlighted(index == selectedRow());
  solutionCell->reloadCell();
}

}

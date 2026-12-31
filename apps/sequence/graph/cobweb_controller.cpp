#include "cobweb_controller.h"
#include "../app.h"
#include <apps/shared/poincare_helpers.h>
#include <apps/shared/sequence_cache_context.h>
#include <poincare/sequence.h>
#include <poincare/serialization_helper.h>
#include <poincare/symbol.h>
#include <algorithm>
#include <assert.h>
#include <cmath>
#include <string.h>

using namespace Poincare;
using namespace Shared;

namespace Sequence {

constexpr int CobwebController::k_maxNumberOfSteps;

CobwebController::CobwebController() :
  PlotController(nullptr),
  m_record(),
  m_firstRank(0),
  m_numberOfSteps(0),
  m_numberOfTerms(0),
  m_terms{}
{
}

static bool dependsOnlyOnPreviousTerm(const Expression & e, char name) {
  if (e.type() == ExpressionNode::Type::Sequence) {
    Expression rank = e.childAtIndex(0);
    if (rank.isIdenticalTo(Symbol::Builder(UCodePointUnknown))) {
      return static_cast<const SymbolAbstract &>(e).name()[0] == name;
    }
  } else if (e.type() == ExpressionNode::Type::Symbol && static_cast<const Symbol &>(e).isSystemSymbol()) {
    return false;
  }
  int numberOfChildren = e.numberOfChildren();
  for (int i = 0; i < numberOfChildren; i++) {
    if (!dependsOnlyOnPreviousTerm(e.childAtIndex(i), name)) {
      return false;
    }
  }
  return true;
}

bool CobwebController::IsSuitable(Shared::Sequence * sequence, SequenceContext * context) {
  return sequence->type() == Shared::Sequence::Type::SingleRecurrence
    && dependsOnlyOnPreviousTerm(sequence->expressionReduced(context), sequence->fullName()[0]);
}

double CobwebController::Next(Shared::Sequence * sequence, double x, SequenceContext * context) {
  SequenceCacheContext<double> cacheContext(context);
  char previousTerm[] = "u(n)";
  previousTerm[0] = sequence->fullName()[0];
  cacheContext.setValueForSymbol(x, Symbol::Builder(previousTerm, strlen(previousTerm)));
  char unknown[CodePoint::MaxCodePointCharLength + 1];
  SerializationHelper::CodePoint(unknown, sizeof(unknown), UCodePointUnknown);
  return PoincareHelpers::ApproximateWithValueForSymbol(sequence->expressionReduced(context), unknown, static_cast<double>(NAN), &cacheContext);
}

bool CobwebController::setSequence(Ion::Storage::Record record, Shared::Sequence * sequence, SequenceContext * context) {
  if (!IsSuitable(sequence, context)) {
    return false;
  }
  m_record = record;
  m_firstRank = sequence->initialRank();
  m_terms[0] = sequence->evaluateXYAtParameter(static_cast<double>(m_firstRank), context).x2();
  m_numberOfTerms = 1;
  m_numberOfSteps = 0;
  // There is something to draw if the first step can be done
  if (!std::isfinite(m_terms[0]) || computeTerms(1) < 1) {
    return false;
  }
  m_numberOfSteps = computeTerms(k_initialNumberOfSteps);
  return true;
}

int CobwebController::computeTerms(int numberOfSteps) {
  assert(m_numberOfTerms > 0);
  numberOfSteps = std::min(numberOfSteps, k_maxNumberOfSteps);
  // Beyond this, the graph can't show anything
  constexpr double maxTerm = 1e30;
  ExpiringPointer<Shared::Sequence> sequence = App::app()->functionStore()->modelForRecord(m_record);
  while (m_numberOfTerms <= numberOfSteps) {
    double next = Next(sequence.operator->(), m_terms[m_numberOfTerms - 1], App::app()->localContext());
    if (!(std::fabs(next) < maxTerm)) {
      break;
    }
    m_terms[m_numberOfTerms++] = next;
  }
  return std::min(numberOfSteps, m_numberOfTerms - 1);
}

void CobwebController::viewWillAppear() {
  ViewController::viewWillAppear();
  setBannerText(1, I18n::translate(I18n::Message::CobwebHelp));
  reload();
}

void CobwebController::reload() {
  char buffer[k_bannerTextSize] = "";
  char name[] = "u(";
  name[0] = m_record.fullName()[0];
  int length = 0;
  for (int i = std::max(0, m_numberOfSteps - 1); i <= m_numberOfSteps; i++) {
    length = AppendText(buffer, length, length > 0 ? "   " : "");
    length = AppendValue(buffer, length, name, m_firstRank + i);
    length = AppendValue(buffer, length, ")=", m_terms[i]);
  }
  setBannerText(0, buffer);
  double min = m_terms[0];
  double max = m_terms[0];
  for (int i = 1; i <= std::max(1, m_numberOfSteps); i++) {
    min = std::min(min, m_terms[i]);
    max = std::max(max, m_terms[i]);
  }
  plotView()->setRange(min, max, min, max);
}

bool CobwebController::setNumberOfSteps(int numberOfSteps) {
  numberOfSteps = computeTerms(std::max(0, numberOfSteps));
  if (numberOfSteps != m_numberOfSteps) {
    m_numberOfSteps = numberOfSteps;
    reload();
  }
  return true;
}

bool CobwebController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Right || event == Ion::Events::Left) {
    return setNumberOfSteps(m_numberOfSteps + (event == Ion::Events::Right ? 1 : -1));
  }
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    return setNumberOfSteps(m_numberOfSteps + 10);
  }
  return false;
}

void CobwebController::drawPlot(const PlotView * view, KDContext * ctx, KDRect rect) const {
  ExpiringPointer<Shared::Sequence> sequence = App::app()->functionStore()->modelForRecord(m_record);
  view->drawCartesianCurve(ctx, rect, view->xMin(), view->xMax(), [](float x, void * model, void * context) {
      return Coordinate2D<float>(x, Next(static_cast<Shared::Sequence *>(model), x, static_cast<SequenceContext *>(context)));
    }, sequence.operator->(), App::app()->localContext(), sequence->color());
  view->drawSegment(ctx, rect, view->xMin(), view->xMin(), view->xMax(), view->xMax(), Palette::SecondaryText, false);
  for (int i = 0; i < m_numberOfSteps; i++) {
    float x = m_terms[i];
    float y = m_terms[i + 1];
    view->drawHorizontalOrVerticalSegment(ctx, rect, PlotView::Axis::Vertical, x, std::min(x, y), std::max(x, y), Palette::PrimaryText, 1);
    view->drawHorizontalOrVerticalSegment(ctx, rect, PlotView::Axis::Horizontal, y, std::min(x, y), std::max(x, y), Palette::PrimaryText, 1);
  }
  view->drawDot(ctx, rect, m_terms[0], m_terms[0], Palette::PrimaryText, PlotView::Size::Small);
  view->drawDot(ctx, rect, m_terms[m_numberOfSteps], m_terms[m_numberOfSteps], sequence->color(), PlotView::Size::Large);
}

}

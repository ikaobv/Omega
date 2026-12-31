#ifndef SEQUENCE_COBWEB_CONTROLLER_H
#define SEQUENCE_COBWEB_CONTROLLER_H

#include <apps/i18n.h>

#include <apps/shared/plot_controller.h>
#include <apps/shared/sequence.h>

namespace Sequence {

/* The successive terms of a sequence u(n+1)=g(u(n)), between the curve y=g(x)
 * and the line y=x. */

class CobwebController : public Shared::PlotController {
public:
  CobwebController();
  // Return false if u(n+1) isn't a function of u(n) alone
  bool setSequence(Ion::Storage::Record record, Shared::Sequence * sequence, Shared::SequenceContext * context);
  // u(n+1) if u(n)=x
  static double Next(Shared::Sequence * sequence, double x, Shared::SequenceContext * context);
  static bool IsSuitable(Shared::Sequence * sequence, Shared::SequenceContext * context);
  const char * title() override { return I18n::translate(I18n::Message::Cobweb); }
  void viewWillAppear() override;
  bool handleEvent(Ion::Events::Event event) override;
  TELEMETRY_ID("SequenceCobweb");
private:
  static constexpr int k_maxNumberOfSteps = 200;
  static constexpr int k_initialNumberOfSteps = 3;
  void drawPlot(const PlotView * view, KDContext * ctx, KDRect rect) const override;
  // Return the number of steps that can be drawn
  int computeTerms(int numberOfSteps);
  bool setNumberOfSteps(int numberOfSteps);
  void reload();
  Ion::Storage::Record m_record;
  int m_firstRank;
  int m_numberOfSteps;
  int m_numberOfTerms; // Already computed
  double m_terms[k_maxNumberOfSteps + 1];
};

}

#endif

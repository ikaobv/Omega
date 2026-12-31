#ifndef SEQUENCE_SEQUENCE_ANALYSIS_H
#define SEQUENCE_SEQUENCE_ANALYSIS_H

namespace Sequence {

/* What the first terms of a sequence suggest about its type, its variation and
 * its limit. Nothing here is a proof. */

class SequenceAnalysis {
public:
  enum class Kind {
    Constant,
    Arithmetic,
    Geometric,
    Other,
    Unknown // There aren't enough terms
  };
  enum class Variation {
    Constant,
    Increasing,
    Decreasing,
    NotMonotonic,
    Unknown
  };
  enum class Limit {
    Finite,
    PlusInfinity,
    MinusInfinity,
    None,
    Unknown
  };

  /* The limit is found with the ranks that are powers of two, so the last
   * interesting rank is 2^9+1. */
  static constexpr int k_maxNumberOfTerms = 514;

  // The first term is the one of rank firstRank
  SequenceAnalysis(const double * terms, int numberOfTerms, int firstRank);
  Kind kind() const { return m_kind; }
  // The difference or the ratio
  double parameter() const { return m_parameter; }
  Variation variation() const { return m_variation; }
  Limit limitType() const { return m_limitType; }
  double limit() const { return m_limit; }
  double limitError() const { return m_limitError; }
private:
  void findKind(const double * terms, int numberOfTerms);
  void findVariation(const double * terms, int numberOfTerms);
  bool findLimitOfAffineRecurrence(const double * terms, int numberOfTerms);
  void findLimit(const double * terms, int numberOfTerms, int firstRank);
  void setFiniteLimit(double limit, double error, double scale);
  Kind m_kind;
  Variation m_variation;
  Limit m_limitType;
  double m_parameter;
  double m_limit;
  double m_limitError;
};

}

#endif

#ifndef ION_SIMULATOR_3DS_QR_DECODER_H
#define ION_SIMULATOR_3DS_QR_DECODER_H

#include <stddef.h>
#include <stdint.h>

struct quirc;

/* Looks for QR codes in the pictures of a camera that doesn't focus. It doesn't
 * depend on the console, so that it can be tried on a computer. */

namespace Ion {
namespace QRScanner {

class Decoder {
public:
  static constexpr int k_width = 640;
  static constexpr int k_height = 480;
  static constexpr size_t k_maxCodeSize = 2953; // For bytes

  /* No preparation reads every picture: small codes need to be enlarged, noise
   * and the grid of a monitor vanish when reducing, and a global threshold
   * doesn't suit uneven light. Use them in turn. */
  enum class Preparation {
    Enlarged, // The middle of the picture, with a local threshold
    Reduced, // The whole picture at half size
    Local, // The whole picture, with a local threshold
    EnlargedGlobal,
    Global
  };
  static constexpr int k_numberOfPreparations = 5;

  typedef void (*CodeAction)(const uint8_t * data, size_t length, void * context);

  Decoder() : m_quirc(nullptr), m_smallQuirc(nullptr), m_sums(nullptr) {}
  bool init();
  void deinit();
  /* RGB565 picture. Return the number of codes read, and set hasSeenCode if
   * there was something like a code. */
  int decode(const uint16_t * picture, Preparation preparation, bool * hasSeenCode, CodeAction action, void * context);

private:
  void applyLocalThreshold(uint8_t * image);
  struct quirc * m_quirc;
  struct quirc * m_smallQuirc;
  uint32_t * m_sums;
};

}
}

#endif

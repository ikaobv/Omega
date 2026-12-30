#include "qr_decoder.h"
#include <ion/src/external/quirc/quirc.h>
#include <algorithm>
#include <stdlib.h>
#include <string.h>

namespace Ion {
namespace QRScanner {

static inline int luminance(uint16_t pixel) {
  // From 0 to 252: green has 6 bits and is most of it
  return ((pixel >> 11) + (pixel & 0x1F)) * 2 + ((pixel >> 5) & 0x3F) * 2;
}

bool Decoder::init() {
  m_quirc = quirc_new();
  m_smallQuirc = quirc_new();
  m_sums = static_cast<uint32_t *>(malloc((k_width + 1) * (k_height + 1) * sizeof(uint32_t)));
  if (m_quirc == nullptr || m_smallQuirc == nullptr || m_sums == nullptr
      || quirc_resize(m_quirc, k_width, k_height) != 0
      || quirc_resize(m_smallQuirc, k_width / 2, k_height / 2) != 0)
  {
    deinit();
    return false;
  }
  return true;
}

void Decoder::deinit() {
  if (m_quirc != nullptr) {
    quirc_destroy(m_quirc);
    m_quirc = nullptr;
  }
  if (m_smallQuirc != nullptr) {
    quirc_destroy(m_smallQuirc);
    m_smallQuirc = nullptr;
  }
  free(m_sums);
  m_sums = nullptr;
}

void Decoder::applyLocalThreshold(uint8_t * image) {
  // Larger than the patterns of the corners, or their middle would be lost
  constexpr int k_radius = 48;
  constexpr int k_stride = k_width + 1;
  memset(m_sums, 0, k_stride * sizeof(uint32_t));
  for (int y = 0; y < k_height; y++) {
    const uint32_t * previous = m_sums + y * k_stride;
    uint32_t * line = m_sums + (y + 1) * k_stride;
    uint32_t sum = 0;
    line[0] = 0;
    for (int x = 0; x < k_width; x++) {
      sum += image[y * k_width + x];
      line[x + 1] = previous[x + 1] + sum;
    }
  }
  for (int y = 0; y < k_height; y++) {
    int top = std::max(0, y - k_radius);
    int bottom = std::min(k_height, y + k_radius + 1);
    const uint32_t * topLine = m_sums + top * k_stride;
    const uint32_t * bottomLine = m_sums + bottom * k_stride;
    for (int x = 0; x < k_width; x++) {
      int left = std::max(0, x - k_radius);
      int right = std::min(k_width, x + k_radius + 1);
      uint32_t sum = bottomLine[right] - bottomLine[left] - topLine[right] + topLine[left];
      uint32_t area = (bottom - top) * (right - left);
      // A bit less than the mean, to ignore the noise of plain areas
      uint8_t * pixel = image + y * k_width + x;
      *pixel = (*pixel + 4) * area < sum ? 0 : 255;
    }
  }
}

int Decoder::decode(const uint16_t * picture, Preparation preparation, bool * hasSeenCode, CodeAction action, void * context) {
  bool isReduced = preparation == Preparation::Reduced;
  struct quirc * decoder = isReduced ? m_smallQuirc : m_quirc;
  uint8_t * image = quirc_begin(decoder, nullptr, nullptr);
  if (isReduced) {
    for (int y = 0; y < k_height; y += 2) {
      const uint16_t * line = picture + y * k_width;
      for (int x = 0; x < k_width; x += 2) {
        *image++ = (luminance(line[x]) + luminance(line[x + 1]) + luminance(line[x + k_width]) + luminance(line[x + k_width + 1])) / 4;
      }
    }
  } else if (preparation == Preparation::Enlarged || preparation == Preparation::EnlargedGlobal) {
    uint8_t * destination = image;
    for (int y = 0; y < k_height; y++) {
      const uint16_t * line = picture + (k_height / 4 + y / 2) * k_width + k_width / 4;
      const uint16_t * nextLine = line + (y % 2) * k_width;
      for (int x = 0; x < k_width; x++) {
        int i = x / 2;
        int j = i + x % 2;
        *destination++ = (luminance(line[i]) + luminance(line[j]) + luminance(nextLine[i]) + luminance(nextLine[j])) / 4;
      }
    }
  } else {
    for (int i = 0; i < k_width * k_height; i++) {
      image[i] = luminance(picture[i]);
    }
  }
  if (preparation == Preparation::Enlarged || preparation == Preparation::Local) {
    applyLocalThreshold(image);
  }
  quirc_end(decoder);

  // They are too large for the stack
  static struct quirc_code code;
  static struct quirc_data data;
  int count = quirc_count(decoder);
  int numberOfCodes = 0;
  for (int i = 0; i < count; i++) {
    quirc_extract(decoder, i, &code);
    quirc_decode_error_t error = quirc_decode(&code, &data);
    if (error == QUIRC_ERROR_DATA_ECC) {
      quirc_flip(&code);
      error = quirc_decode(&code, &data);
    }
    if (error == QUIRC_SUCCESS && data.payload_len > 0 && data.payload_len <= static_cast<int>(k_maxCodeSize)) {
      action(data.payload, data.payload_len, context);
      numberOfCodes++;
    }
  }
  *hasSeenCode = count > 0;
  return numberOfCodes;
}

}
}

#ifndef ESCHER_IMAGE_VIEW_H
#define ESCHER_IMAGE_VIEW_H

#include <escher/view.h>
#include <escher/image.h>

class ImageView : public View {
public:
  ImageView();
  void setImage(const Image * image);
  void setImage(const uint8_t *data, size_t dataLength);
  // By default, the images change in dark mode
  void setAdaptedToDarkMode(bool adapted) { m_isAdaptedToDarkMode = adapted; }
  void drawRect(KDContext * ctx, KDRect rect) const override;
private:
  const Image * m_image;
  const uint8_t * m_data;
  size_t m_dataLength;
  bool m_isAdaptedToDarkMode;
};

#endif

/*
 * GPUPixel
 *
 * Created by PixPark on 2025/12/03.
 * Copyright © 2025 PixPark. All rights reserved.
 */

#pragma once

#include "gpupixel/filter/filter.h"
#include "gpupixel/gpupixel_define.h"
#include "gpupixel/utils/math_toolbox.h"

namespace gpupixel {
class GPUPIXEL_API MosaicFilter : public Filter {
 public:
  static std::shared_ptr<MosaicFilter> Create();
  bool Init();
  virtual bool DoRender(bool updateSinks = true) override;

  void setCenterX(float x);
  void setCenterY(float y);
  void setPixelSize(float pixel_size);
  void SetRadius(float radius);

 protected:
  MosaicFilter() {}

  // Center of mosaic region, in texture coordinates [0, 1].
  Vector2 center_;

  // Pixel size of mosaic blocks, normalized to [0, 1] in X.
  float pixel_size_;

  // Radius of mosaic region, in texture coordinates [0, 1].
  float radius_;
};

}  // namespace gpupixel



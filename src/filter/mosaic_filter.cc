/*
 * GPUPixel
 *
 * Created by PixPark on 2025/12/03.
 * Copyright © 2025 PixPark. All rights reserved.
 */

#include "gpupixel/filter/mosaic_filter.h"
#include "core/gpupixel_context.h"

namespace gpupixel {

#if defined(GPUPIXEL_GLES_SHADER)
const std::string kMosaicFragmentShaderString = R"(
    uniform highp float pixelSize;
    uniform highp float aspectRatio;
    uniform highp vec2 center;
    uniform highp float radius;

    uniform sampler2D inputImageTexture;
    varying highp vec2 textureCoordinate;

    void main() {
      highp vec2 textureCoordinateToUse =
          vec2(textureCoordinate.x,
               (textureCoordinate.y * aspectRatio + 0.5 - 0.5 * aspectRatio));

      highp float distanceFromCenter = distance(center, textureCoordinateToUse);
      lowp float insideMask = step(distanceFromCenter, radius);

      highp vec2 pixelSizeVec = vec2(pixelSize, pixelSize / aspectRatio);
      highp vec2 samplePos =
          floor(textureCoordinate / pixelSizeVec) * pixelSizeVec +
          0.5 * pixelSizeVec;

      lowp vec4 mosaicColor = texture2D(inputImageTexture, samplePos);
      lowp vec4 originalColor = texture2D(inputImageTexture, textureCoordinate);

      gl_FragColor = mix(originalColor, mosaicColor, insideMask);
    })";
#elif defined(GPUPIXEL_GL_SHADER)
const std::string kMosaicFragmentShaderString = R"(
    uniform float pixelSize;
    uniform float aspectRatio;
    uniform vec2 center;
    uniform float radius;

    uniform sampler2D inputImageTexture;
    varying vec2 textureCoordinate;

    void main() {
      vec2 textureCoordinateToUse =
          vec2(textureCoordinate.x,
               (textureCoordinate.y * aspectRatio + 0.5 - 0.5 * aspectRatio));

      float distanceFromCenter = distance(center, textureCoordinateToUse);
      float insideMask = step(distanceFromCenter, radius);

      vec2 pixelSizeVec = vec2(pixelSize, pixelSize / aspectRatio);
      vec2 samplePos =
          floor(textureCoordinate / pixelSizeVec) * pixelSizeVec +
          0.5 * pixelSizeVec;

      vec4 mosaicColor = texture2D(inputImageTexture, samplePos);
      vec4 originalColor = texture2D(inputImageTexture, textureCoordinate);

      gl_FragColor = mix(originalColor, mosaicColor, insideMask);
    })";
#endif

std::shared_ptr<MosaicFilter> MosaicFilter::Create() {
  auto ret = std::shared_ptr<MosaicFilter>(new MosaicFilter());
  gpupixel::GPUPixelContext::GetInstance()->SyncRunWithContext([&] {
    if (ret && !ret->Init()) {
      ret.reset();
    }
  });
  return ret;
}

bool MosaicFilter::Init() {
  if (!InitWithFragmentShaderString(kMosaicFragmentShaderString)) {
    return false;
  }

  // Default center at image center.
  setCenterX(0.5f);
  RegisterProperty("centerX", center_.x,
                   "The x coordinate of mosaic center, default 0.5.",
                   [this](float& x) { setCenterX(x); });

  setCenterY(0.5f);
  RegisterProperty("centerY", center_.y,
                   "The y coordinate of mosaic center, default 0.5.",
                   [this](float& y) { setCenterY(y); });

  setPixelSize(0.05f);
  RegisterProperty(
      "pixelSize", pixel_size_,
      "The size of a pixel block for mosaic, ranges from 0 to 1.",
      [this](float& pixel_size) { setPixelSize(pixel_size); });

  SetRadius(0.25f);
  RegisterProperty(
      "radius", radius_,
      "The radius of the mosaic region, ranging from 0.0 to 1.0.",
      [this](float& radius) { SetRadius(radius); });

  return true;
}

bool MosaicFilter::DoRender(bool updateSinks) {
  // Set uniforms that depend on framebuffer size.
  std::shared_ptr<GPUPixelFramebuffer> firstInputFramebuffer =
      input_framebuffers_.begin()->second.frame_buffer;
  float aspectRatio = firstInputFramebuffer->GetHeight() /
                      static_cast<float>(firstInputFramebuffer->GetWidth());
  filter_program_->SetUniformValue("aspectRatio", aspectRatio);

  // Clamp pixel size to be at least one texel wide.
  float pixelSize = pixel_size_;
  float singlePixelWidth =
      1.0f / static_cast<float>(firstInputFramebuffer->GetWidth());
  if (pixelSize < singlePixelWidth) {
    pixelSize = singlePixelWidth;
  }

  filter_program_->SetUniformValue("pixelSize", pixelSize);
  filter_program_->SetUniformValue("center", center_);
  filter_program_->SetUniformValue("radius", radius_);

  return Filter::DoRender(updateSinks);
}

void MosaicFilter::setCenterX(float x) {
  center_.x = x;
}

void MosaicFilter::setCenterY(float y) {
  center_.y = y;
}

void MosaicFilter::setPixelSize(float pixel_size) {
  pixel_size_ = pixel_size;
  if (pixel_size_ > 1.0f) {
    pixel_size_ = 1.0f;
  } else if (pixel_size_ < 0.0f) {
    pixel_size_ = 0.0f;
  }
}

void MosaicFilter::SetRadius(float radius) {
  radius_ = radius;
  if (radius_ < 0.0f) {
    radius_ = 0.0f;
  } else if (radius_ > 1.0f) {
    radius_ = 1.0f;
  }
}

}  // namespace gpupixel



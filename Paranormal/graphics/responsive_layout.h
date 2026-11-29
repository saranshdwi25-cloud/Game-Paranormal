#pragma once
#include <algorithm>

class ResponsiveLayout {
public:
    static constexpr float ReferenceWidth = 1600.0f;
    static constexpr float ReferenceHeight = 720.0f;
private:
    float width = ReferenceWidth;
    float height = ReferenceHeight;
    float scaleFactor = 1.0f;
public:
    void update(float drawableWidth, float drawableHeight) {
        width = std::max(1.0f, drawableWidth);
        height = std::max(1.0f, drawableHeight);
        scaleFactor = std::max(0.20f, std::min(width / ReferenceWidth, height / ReferenceHeight));
    }
    float widthPx() const { return width; }
    float heightPx() const { return height; }
    float scale() const { return scaleFactor; }
    float centerX() const { return width * 0.5f; }
    float centerY() const { return height * 0.5f; }
    float x(float referenceX) const { return referenceX * scaleFactor; }
    float y(float referenceY) const { return referenceY * scaleFactor; }
};

#pragma once
#include <algorithm>
#include "openGLES.h"
#include "graphics_config.h"
#include "graphics_presets.h"

// Centralized graphics state & hardware-capability clamp manager.
// Ensures presets never request unsupported MSAA/texture limits and avoids redundant FBO rebuilds.
class GraphicsManager {
private:
    GraphicsConfig currentConfig;
    bool dirty = true;

public:
    void initialize(QualityPreset initialPreset, const gles::Capabilities& caps) {
        applyPreset(initialPreset, caps);
    }

    void applyPreset(QualityPreset preset, const gles::Capabilities& caps) {
        AtmosphereSettings prevAtm = currentConfig.atmosphere;
        bool prevOverlay = currentConfig.showPerformanceOverlay;

        GraphicsConfig next = GraphicsPresets::build(preset, prevOverlay);
        next.atmosphere = prevAtm;

        // Clamp against actual device OpenGL ES 3.0 hardware limits
        if (next.shadowResolution > caps.maxTextureSize && caps.maxTextureSize > 0) {
            next.shadowResolution = caps.maxTextureSize;
        }
        if (next.aaMode == AntiAliasingMode::MSAA4x && caps.maxSamples < 4) {
            next.aaMode = (caps.maxSamples >= 2) ? AntiAliasingMode::MSAA2x : AntiAliasingMode::FXAA;
        } else if (next.aaMode == AntiAliasingMode::MSAA2x && caps.maxSamples < 2) {
            next.aaMode = AntiAliasingMode::FXAA;
        }
        if (!caps.textureFilterAnisotropic) {
            next.anisotropicFilteringEnabled = false;
        }

        currentConfig = next;
        dirty = true;
    }

    void setAtmospherePreset(AtmospherePreset preset) {
        currentConfig.atmosphere = AtmosphereSettings::fromPreset(preset);
    }

    void togglePerformanceOverlay() {
        currentConfig.showPerformanceOverlay = !currentConfig.showPerformanceOverlay;
    }

    void setPerformanceOverlayEnabled(bool enabled) {
        currentConfig.showPerformanceOverlay = enabled;
    }

    GraphicsConfig& getConfig() { return currentConfig; }
    const GraphicsConfig& getConfig() const { return currentConfig; }
    QualityPreset getActivePreset() const { return currentConfig.quality; }

    bool consumeDirty() {
        if (dirty) {
            dirty = false;
            return true;
        }
        return false;
    }
};

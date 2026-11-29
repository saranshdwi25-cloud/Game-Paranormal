#pragma once
#include "math3d.h"

enum class QualityPreset {
    Low = 0,
    Medium = 1,
    High = 2,
    Ultra = 3
};

enum class AntiAliasingMode {
    None = 0,
    FXAA = 1,
    MSAA2x = 2,
    MSAA4x = 3
};

enum class AtmospherePreset {
    ClearNight = 0,
    LightMist = 1,
    DenseFog = 2
};

struct AtmosphereSettings {
    AtmospherePreset preset = AtmospherePreset::LightMist;
    Vec3 fogColor = Vec3(0.052f, 0.076f, 0.108f);
    float fogDensity = 0.030f;
    float fogStart = 4.5f;
    float fogEnd = 68.0f;
    float heightFalloff = 0.08f;
    float horizonBlend = 0.80f;

    static AtmosphereSettings fromPreset(AtmospherePreset p) {
        AtmosphereSettings s;
        s.preset = p;
        switch (p) {
            case AtmospherePreset::ClearNight:
                s.fogColor = Vec3(0.042f, 0.064f, 0.098f);
                s.fogDensity = 0.015f;
                s.fogStart = 8.0f;
                s.fogEnd = 96.0f;
                s.heightFalloff = 0.10f;
                s.horizonBlend = 0.65f;
                break;
            case AtmospherePreset::LightMist:
                s.fogColor = Vec3(0.056f, 0.082f, 0.114f);
                s.fogDensity = 0.030f;
                s.fogStart = 4.0f;
                s.fogEnd = 66.0f;
                s.heightFalloff = 0.075f;
                s.horizonBlend = 0.82f;
                break;
            case AtmospherePreset::DenseFog:
                s.fogColor = Vec3(0.078f, 0.102f, 0.130f);
                s.fogDensity = 0.062f;
                s.fogStart = 1.5f;
                s.fogEnd = 36.0f;
                s.heightFalloff = 0.048f;
                s.horizonBlend = 0.94f;
                break;
        }
        return s;
    }
};

struct GraphicsConfig {
    QualityPreset quality = QualityPreset::Medium;
    AntiAliasingMode aaMode = AntiAliasingMode::MSAA2x;
    AtmosphereSettings atmosphere = AtmosphereSettings::fromPreset(AtmospherePreset::LightMist);

    // Shadow quality settings
    bool shadowsEnabled = true;
    int shadowResolution = 512;
    int shadowPcfSamples = 4; // 1 (hard), 4 (2x2), 5 (rotated-disk 5-tap)
    float shadowBias = 0.0020f;
    float shadowDistance = 22.0f;

    // Local lighting & surface micro-detail
    int maxLocalLights = 4;
    bool normalMappingEnabled = true;
    bool anisotropicFilteringEnabled = true;
    bool specularReflectionsEnabled = true;
    bool cavityAoEnabled = true;
    float fogQuality = 1.0f; // 0.0 = fast linear fog, 1.0 = exponential + height fog

    // Post-processing settings
    float postProcessScale = 0.85f;
    bool bloomEnabled = true;
    int bloomMipDivisor = 4;
    float bloomThreshold = 0.96f;
    float bloomIntensity = 0.24f;

    bool toneMappingEnabled = true;
    float exposure = 1.12f;

    bool colorGradingEnabled = true;
    float contrast = 1.08f;
    float saturation = 0.92f;
    Vec3 shadowTint = Vec3(0.91f, 0.96f, 1.06f);
    Vec3 highlightTint = Vec3(1.04f, 1.00f, 0.95f);

    bool vignetteEnabled = true;
    float vignetteRadius = 0.78f;
    float vignetteSoftness = 0.48f;
    float vignetteIntensity = 0.36f;

    bool filmGrainEnabled = true;
    float filmGrainIntensity = 0.014f;

    bool chromaticAberrationEnabled = false;
    float chromaticAberrationStrength = 0.0f;

    // Developer diagnostics overlay (disabled by default)
    bool showPerformanceOverlay = false;

    const char* getQualityName() const {
        switch (quality) {
            case QualityPreset::Low:    return "LOW";
            case QualityPreset::Medium: return "MEDIUM";
            case QualityPreset::High:   return "HIGH";
            case QualityPreset::Ultra:  return "ULTRA";
            default:                    return "MEDIUM";
        }
    }
};

#pragma once
#include "graphics_config.h"

class GraphicsPresets {
public:
    static GraphicsConfig build(QualityPreset preset, bool preserveOverlay = false) {
        GraphicsConfig cfg;
        cfg.quality = preset;
        cfg.showPerformanceOverlay = preserveOverlay;

        switch (preset) {
            case QualityPreset::Low:
                cfg.aaMode = AntiAliasingMode::FXAA;
                cfg.shadowsEnabled = true;
                cfg.shadowResolution = 384;
                cfg.shadowPcfSamples = 1;
                cfg.shadowBias = 0.0028f;
                cfg.shadowDistance = 16.0f;
                cfg.maxLocalLights = 2;
                cfg.normalMappingEnabled = false;
                cfg.anisotropicFilteringEnabled = false;
                cfg.specularReflectionsEnabled = false;
                cfg.cavityAoEnabled = false;
                cfg.fogQuality = 0.0f;
                cfg.postProcessScale = 0.75f;
                cfg.bloomEnabled = false;
                cfg.bloomMipDivisor = 4;
                cfg.bloomIntensity = 0.0f;
                cfg.toneMappingEnabled = true;
                cfg.exposure = 1.12f;
                cfg.colorGradingEnabled = true;
                cfg.vignetteEnabled = true;
                cfg.vignetteIntensity = 0.30f;
                cfg.filmGrainEnabled = false;
                break;

            case QualityPreset::Medium:
                cfg.aaMode = AntiAliasingMode::MSAA2x;
                cfg.shadowsEnabled = true;
                cfg.shadowResolution = 512;
                cfg.shadowPcfSamples = 4;
                cfg.shadowBias = 0.0021f;
                cfg.shadowDistance = 20.0f;
                cfg.maxLocalLights = 4;
                cfg.normalMappingEnabled = true;
                cfg.anisotropicFilteringEnabled = true;
                cfg.specularReflectionsEnabled = true;
                cfg.cavityAoEnabled = true;
                cfg.fogQuality = 1.0f;
                cfg.postProcessScale = 0.85f;
                cfg.bloomEnabled = true;
                cfg.bloomMipDivisor = 4;
                cfg.bloomThreshold = 0.96f;
                cfg.bloomIntensity = 0.24f;
                cfg.toneMappingEnabled = true;
                cfg.exposure = 1.12f;
                cfg.colorGradingEnabled = true;
                cfg.vignetteEnabled = true;
                cfg.vignetteIntensity = 0.35f;
                cfg.filmGrainEnabled = true;
                cfg.filmGrainIntensity = 0.013f;
                break;

            case QualityPreset::High:
                cfg.aaMode = AntiAliasingMode::MSAA2x;
                cfg.shadowsEnabled = true;
                cfg.shadowResolution = 768;
                cfg.shadowPcfSamples = 5;
                cfg.shadowBias = 0.0018f;
                cfg.shadowDistance = 24.0f;
                cfg.maxLocalLights = 5;
                cfg.normalMappingEnabled = true;
                cfg.anisotropicFilteringEnabled = true;
                cfg.specularReflectionsEnabled = true;
                cfg.cavityAoEnabled = true;
                cfg.fogQuality = 1.0f;
                cfg.postProcessScale = 0.95f;
                cfg.bloomEnabled = true;
                cfg.bloomMipDivisor = 4;
                cfg.bloomThreshold = 0.94f;
                cfg.bloomIntensity = 0.26f;
                cfg.toneMappingEnabled = true;
                cfg.exposure = 1.13f;
                cfg.colorGradingEnabled = true;
                cfg.vignetteEnabled = true;
                cfg.vignetteIntensity = 0.38f;
                cfg.filmGrainEnabled = true;
                cfg.filmGrainIntensity = 0.016f;
                break;

            case QualityPreset::Ultra:
                cfg.aaMode = AntiAliasingMode::MSAA4x;
                cfg.shadowsEnabled = true;
                cfg.shadowResolution = 1024;
                cfg.shadowPcfSamples = 5;
                cfg.shadowBias = 0.0015f;
                cfg.shadowDistance = 28.0f;
                cfg.maxLocalLights = 6;
                cfg.normalMappingEnabled = true;
                cfg.anisotropicFilteringEnabled = true;
                cfg.specularReflectionsEnabled = true;
                cfg.cavityAoEnabled = true;
                cfg.fogQuality = 1.0f;
                cfg.postProcessScale = 1.0f;
                cfg.bloomEnabled = true;
                cfg.bloomMipDivisor = 3;
                cfg.bloomThreshold = 0.92f;
                cfg.bloomIntensity = 0.28f;
                cfg.toneMappingEnabled = true;
                cfg.exposure = 1.14f;
                cfg.colorGradingEnabled = true;
                cfg.vignetteEnabled = true;
                cfg.vignetteIntensity = 0.40f;
                cfg.filmGrainEnabled = true;
                cfg.filmGrainIntensity = 0.018f;
                break;
        }
        return cfg;
    }
};

#pragma once
#include <GLES3/gl3.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include "math3d.h"
#include "../World/21st_street/systems/electricity_system.h"

struct Material {
    Vec3 baseColor = Vec3(0.80f, 0.80f, 0.80f);
    float ambientStrength = 0.34f;
    float diffuseStrength = 0.66f;
    float specularStrength = 0.25f;
    float shininess = 24.0f;
    Vec3 emissiveColor = Vec3(0.0f, 0.0f, 0.0f);
    float emissiveIntensity = 0.0f;
    float alpha = 1.0f;
};

struct FlashlightState {
    bool enabled = true;
    Vec3 position = Vec3(0.0f, 1.7f, 8.0f);
    Vec3 direction = Vec3(0.0f, 0.0f, -1.0f);
    Vec3 color = Vec3(1.00f, 0.95f, 0.86f);
    float intensity = 2.75f;
    float innerCos = 0.942f;
    float outerCos = 0.805f;
    float range = 28.0f;
};

struct ActivePointLight {
    Vec3 position = Vec3(0.0f, 2.0f, 0.0f);
    Vec3 color = Vec3(1.0f, 0.85f, 0.65f);
    float radius = 0.0f;
};

class LightingSystem {
private:
    Vec3 lastSortFocusPos = Vec3(1e6f, 1e6f, 1e6f);
    int lastMaxAllowedLights = -1;
    uint32_t lastPoweredMask = 0xFFFFFFFFu;
    int cachedFixtureIndices[6] = {-1, -1, -1, -1, -1, -1};
    int cachedFixtureCount = 0;

public:
    static constexpr int MAX_LOCAL_LIGHTS = 6;

    Vec3 lightDirection = Vec3(0.42f, 0.76f, 0.49f).normalized();
    Vec3 lightColor = Vec3(0.56f, 0.68f, 0.90f);
    Vec3 ambientColor = Vec3(0.55f, 0.68f, 0.85f); // Preserved for protected EMF meter
    Vec3 skyAmbientColor = Vec3(0.16f, 0.22f, 0.32f);
    Vec3 groundBounceColor = Vec3(0.10f, 0.09f, 0.08f);
    float globalIntensity = 1.05f;

    FlashlightState flashlight;
    ActivePointLight localLights[MAX_LOCAL_LIGHTS];
    int activeLocalLightCount = 0;

    void setDirection(const Vec3& dir) {
        Vec3 n = dir.normalized();
        if (n.length() > 0.001f) {
            lightDirection = n;
        }
    }

    void setIntensity(float intensity) {
        globalIntensity = clampf(intensity, 0.0f, 3.0f);
    }

    void updateFlashlight(const Vec3& eyePos, const Vec3& forwardDir, const Vec3& rightDir, const Vec3& upDir) {
        flashlight.position = eyePos - rightDir * 0.14f - upDir * 0.10f + forwardDir * 0.10f;
        flashlight.direction = forwardDir.normalized();
    }

    void updateFromElectricity(
        const street21::ElectricitySystem& elec,
        const Vec3& focusPos,
        float elapsedTime,
        int maxAllowedLights = MAX_LOCAL_LIGHTS
    ) {
        int cap = std::max(0, std::min(maxAllowedLights, MAX_LOCAL_LIGHTS));
        if (cap == 0) {
            for (int i = 0; i < MAX_LOCAL_LIGHTS; ++i) localLights[i].radius = 0.0f;
            activeLocalLightCount = 0;
            cachedFixtureCount = 0;
            return;
        }

        size_t total = elec.getFixtureCount();
        uint32_t poweredMask = 0;
        for (size_t i = 0; i < total && i < 32; ++i) {
            if (elec.getFixture(i).isPowered) {
                poweredMask |= (1u << i);
            }
        }

        Vec3 moveDelta = focusPos - lastSortFocusPos;
        bool needResort =
            (poweredMask != lastPoweredMask) ||
            (cap != lastMaxAllowedLights) ||
            (dot3(moveDelta, moveDelta) > 0.0625f); // Re-sort only when player moves > 0.25m or switches toggle

        if (needResort) {
            lastSortFocusPos = focusPos;
            lastMaxAllowedLights = cap;
            lastPoweredMask = poweredMask;

            struct Candidate {
                int idx;
                float distSq;
            };
            Candidate candidates[32];
            int candCount = 0;

            for (size_t i = 0; i < total && candCount < 32; ++i) {
                const street21::LightFixture& f = elec.getFixture(i);
                if (!f.isPowered) continue;
                Vec3 d = f.position - focusPos;
                candidates[candCount++] = {static_cast<int>(i), dot3(d, d)};
            }

            for (int i = 1; i < candCount; ++i) {
                Candidate key = candidates[i];
                int j = i - 1;
                while (j >= 0 && candidates[j].distSq > key.distSq) {
                    candidates[j + 1] = candidates[j];
                    --j;
                }
                candidates[j + 1] = key;
            }

            cachedFixtureCount = std::min(candCount, cap);
            for (int i = 0; i < cachedFixtureCount; ++i) {
                cachedFixtureIndices[i] = candidates[i].idx;
            }
        }

        for (int i = 0; i < MAX_LOCAL_LIGHTS; ++i) {
            localLights[i].radius = 0.0f;
        }

        activeLocalLightCount = cachedFixtureCount;
        for (int i = 0; i < cachedFixtureCount; ++i) {
            const street21::LightFixture& f = elec.getFixture(static_cast<size_t>(cachedFixtureIndices[i]));
            float flicker = 1.0f;
            if (f.flickerTimer > 0.0f) {
                flicker = 1.0f - f.flickerIntensity * (0.5f + 0.5f * std::sin(elapsedTime * 37.0f + i * 2.1f));
            }
            localLights[i].position = f.position;
            localLights[i].color = f.color * (f.baseIntensity * flicker);
            localLights[i].radius = f.radius;
        }
    }

    void applySceneLighting(
        GLint uLightDirLoc,
        GLint uLightColorLoc,
        GLint uSkyAmbientLoc,
        GLint uGroundAmbientLoc,
        GLint uFlashPosLoc,
        GLint uFlashDirLoc,
        GLint uFlashColorLoc,
        GLint uFlashParamsLoc,
        GLint uPointPosArrayLoc,
        GLint uPointColorArrayLoc,
        GLint uActiveLightCountLoc
    ) const {
        Vec3 dir = lightDirection.normalized();
        if (uLightDirLoc >= 0) glUniform3f(uLightDirLoc, dir.x, dir.y, dir.z);
        if (uLightColorLoc >= 0) {
            glUniform3f(
                uLightColorLoc,
                lightColor.x * globalIntensity,
                lightColor.y * globalIntensity,
                lightColor.z * globalIntensity
            );
        }
        if (uSkyAmbientLoc >= 0) {
            glUniform3f(uSkyAmbientLoc, skyAmbientColor.x, skyAmbientColor.y, skyAmbientColor.z);
        }
        if (uGroundAmbientLoc >= 0) {
            glUniform3f(uGroundAmbientLoc, groundBounceColor.x, groundBounceColor.y, groundBounceColor.z);
        }

        if (uFlashPosLoc >= 0) {
            glUniform3f(uFlashPosLoc, flashlight.position.x, flashlight.position.y, flashlight.position.z);
        }
        if (uFlashDirLoc >= 0) {
            glUniform3f(uFlashDirLoc, flashlight.direction.x, flashlight.direction.y, flashlight.direction.z);
        }
        if (uFlashColorLoc >= 0) {
            float fInt = flashlight.enabled ? flashlight.intensity : 0.0f;
            glUniform3f(
                uFlashColorLoc,
                flashlight.color.x * fInt,
                flashlight.color.y * fInt,
                flashlight.color.z * fInt
            );
        }
        if (uFlashParamsLoc >= 0) {
            glUniform3f(uFlashParamsLoc, flashlight.innerCos, flashlight.outerCos, flashlight.range);
        }

        if (uActiveLightCountLoc >= 0) {
            glUniform1i(uActiveLightCountLoc, activeLocalLightCount);
        }

        float posArr[MAX_LOCAL_LIGHTS * 4] = {};
        float colArr[MAX_LOCAL_LIGHTS * 3] = {};
        for (int i = 0; i < MAX_LOCAL_LIGHTS; ++i) {
            posArr[i * 4 + 0] = localLights[i].position.x;
            posArr[i * 4 + 1] = localLights[i].position.y;
            posArr[i * 4 + 2] = localLights[i].position.z;
            posArr[i * 4 + 3] = localLights[i].radius;

            colArr[i * 3 + 0] = localLights[i].color.x;
            colArr[i * 3 + 1] = localLights[i].color.y;
            colArr[i * 3 + 2] = localLights[i].color.z;
        }

        if (uPointPosArrayLoc >= 0) {
            glUniform4fv(uPointPosArrayLoc, MAX_LOCAL_LIGHTS, posArr);
        }
        if (uPointColorArrayLoc >= 0) {
            glUniform3fv(uPointColorArrayLoc, MAX_LOCAL_LIGHTS, colArr);
        }
    }

    void applyMaterial(
        const Material& mat,
        GLint uBaseColorLoc,
        GLint uLightingParamsLoc,
        GLint uSurfaceParamsLoc,
        GLint uEmissiveLoc,
        bool suppressEmissive = false
    ) const {
        if (uBaseColorLoc >= 0) {
            glUniform4f(uBaseColorLoc, mat.baseColor.x, mat.baseColor.y, mat.baseColor.z, mat.alpha);
        }
        if (uLightingParamsLoc >= 0) {
            glUniform2f(uLightingParamsLoc, mat.ambientStrength, mat.diffuseStrength);
        }
        if (uSurfaceParamsLoc >= 0) {
            glUniform2f(uSurfaceParamsLoc, mat.specularStrength, mat.shininess);
        }
        if (uEmissiveLoc >= 0) {
            float eInt = suppressEmissive ? 0.0f : mat.emissiveIntensity;
            glUniform4f(
                uEmissiveLoc,
                mat.emissiveColor.x,
                mat.emissiveColor.y,
                mat.emissiveColor.z,
                eInt
            );
        }
    }

    static Vec3 computeFaceNormal(const Vec3& a, const Vec3& b, const Vec3& c) {
        return cross3(b - a, c - a).normalized();
    }
};

#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include "openGLES.h"
#include "gl_state_cache.h"
#include "math3d.h"
#include "lighting.h"
#include "../Core/ResourceManager.h"

enum class WorldMaterialType {
    DampEarthGround = 0,
    WeatheredConcrete = 1,
    RustedIronMetal = 2,
    AgedTimberWood = 3,
    LanternBeacon = 4
};

struct PBRSurfaceMaterial {
    Material base;
    GLuint albedoTex = 0;
    GLuint normalTex = 0;
    GLuint roughMetalTex = 0; // R: roughness, G: metallic, B: ambient occlusion
    float uvTiling = 1.0f;
    float normalStrength = 1.0f;
};

class WorldMaterialLibrary {
private:
    PBRSurfaceMaterial materials[5];
    bool initialized = false;
    float appliedAnisotropy = -1.0f;

    static uint32_t hash2D(uint32_t x, uint32_t y, uint32_t seed) {
        uint32_t h = x * 374761393u + y * 668265263u + seed * 1442695041u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }

    static float fbmTileable(float u, float v, float baseFreq, int octaves, uint32_t seed) {
        float sum = 0.0f;
        float amp = 0.5f;
        float freq = baseFreq;
        float norm = 0.0f;

        for (int o = 0; o < octaves; ++o) {
            float x = u * freq;
            float y = v * freq;
            int period = static_cast<int>(freq);
            if (period < 1) period = 1;

            int xi = static_cast<int>(std::floor(x));
            int yi = static_cast<int>(std::floor(y));
            float xf = x - static_cast<float>(xi);
            float yf = y - static_cast<float>(yi);

            auto sampleWrap = [&](int sx, int sy) -> float {
                uint32_t wx = static_cast<uint32_t>(((sx % period) + period) % period);
                uint32_t wy = static_cast<uint32_t>(((sy % period) + period) % period);
                return static_cast<float>(hash2D(wx, wy, seed + static_cast<uint32_t>(o * 37)) & 0xFFFFu) / 65535.0f;
            };

            float su = xf * xf * (3.0f - 2.0f * xf);
            float sv = yf * yf * (3.0f - 2.0f * yf);
            float n00 = sampleWrap(xi, yi);
            float n10 = sampleWrap(xi + 1, yi);
            float n01 = sampleWrap(xi, yi + 1);
            float n11 = sampleWrap(xi + 1, yi + 1);
            float n = (n00 + (n10 - n00) * su) + ((n01 - n00) + (n00 - n10 - n01 + n11) * su) * sv;

            sum += n * amp;
            norm += amp;
            amp *= 0.5f;
            freq *= 2.0f;
        }
        return norm > 0.0f ? (sum / norm) : 0.5f;
    }

    static float smoothstep(float edge0, float edge1, float x) {
        float t = clampf((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }

    static void buildNormalFromHeight(
        int W, int H,
        const std::vector<float>& heightMap,
        float strength,
        std::vector<uint8_t>& outNormalRGBA
    ) {
        for (int y = 0; y < H; ++y) {
            int ym = (y - 1 + H) % H;
            int yp = (y + 1) % H;
            for (int x = 0; x < W; ++x) {
                int xm = (x - 1 + W) % W;
                int xp = (x + 1) % W;

                float dX = (heightMap[y * W + xp] - heightMap[y * W + xm]) * strength;
                float dY = (heightMap[yp * W + x] - heightMap[ym * W + x]) * strength;

                Vec3 n(-dX, -dY, 1.0f);
                n = n.normalized();

                int idx = (y * W + x) * 4;
                outNormalRGBA[idx + 0] = static_cast<uint8_t>(clampf((n.x * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
                outNormalRGBA[idx + 1] = static_cast<uint8_t>(clampf((n.y * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
                outNormalRGBA[idx + 2] = static_cast<uint8_t>(clampf((n.z * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
                outNormalRGBA[idx + 3] = 255;
            }
        }
    }

    void generateOrFetchCachedTextures(
        WorldMaterialType type,
        float aniso,
        ResourceManager& resources,
        std::vector<uint8_t>& scratchAlbedo,
        std::vector<uint8_t>& scratchRma,
        std::vector<uint8_t>& scratchNormal,
        std::vector<float>& scratchHeight
    ) {
        int typeIdx = static_cast<int>(type);
        char keyAlb[48], keyNrm[48], keyRma[48];
        std::snprintf(keyAlb, sizeof(keyAlb), "world_mat_%d_albedo", typeIdx);
        std::snprintf(keyNrm, sizeof(keyNrm), "world_mat_%d_normal", typeIdx);
        std::snprintf(keyRma, sizeof(keyRma), "world_mat_%d_rma", typeIdx);

        CachedTexture* cAlb = resources.getTexture(keyAlb);
        CachedTexture* cNrm = resources.getTexture(keyNrm);
        CachedTexture* cRma = resources.getTexture(keyRma);

        PBRSurfaceMaterial& dst = materials[typeIdx];
        if (cAlb && cNrm && cRma) {
            dst.albedoTex = cAlb->id;
            dst.normalTex = cNrm->id;
            dst.roughMetalTex = cRma->id;
            return;
        }

        const int W = 256, H = 256;
        for (int y = 0; y < H; ++y) {
            float v = static_cast<float>(y) / static_cast<float>(H);
            for (int x = 0; x < W; ++x) {
                float u = static_cast<float>(x) / static_cast<float>(W);
                int idx = (y * W + x) * 4;

                if (type == WorldMaterialType::DampEarthGround) {
                    float nMacro = fbmTileable(u, v, 4.0f, 4, 101u);
                    float nMid   = fbmTileable(u, v, 12.0f, 3, 211u);
                    float nFine  = fbmTileable(u, v, 32.0f, 2, 307u);
                    float h = 0.48f * nMacro + 0.32f * nMid + 0.20f * nFine;
                    scratchHeight[y * W + x] = h;

                    float moisture = smoothstep(0.34f, 0.72f, nMacro);
                    float moss = smoothstep(0.62f, 0.84f, nMid * 0.72f + nMacro * 0.28f);

                    Vec3 drySoil(0.25f, 0.18f, 0.12f);
                    Vec3 wetSoil(0.10f, 0.08f, 0.06f);
                    Vec3 mossCol(0.12f, 0.18f, 0.10f);

                    Vec3 col = drySoil * (1.0f - moisture) + wetSoil * moisture;
                    col = col * (1.0f - moss * 0.55f) + mossCol * (moss * 0.55f);
                    col = col * (0.76f + 0.46f * nFine);

                    scratchAlbedo[idx + 0] = static_cast<uint8_t>(clampf(col.x * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 1] = static_cast<uint8_t>(clampf(col.y * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 2] = static_cast<uint8_t>(clampf(col.z * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 3] = 255;

                    float rough = clampf(0.92f - 0.52f * moisture + 0.08f * (nFine - 0.5f), 0.30f, 0.98f);
                    float ao = clampf(0.60f + 0.40f * h, 0.0f, 1.0f);
                    scratchRma[idx + 0] = static_cast<uint8_t>(rough * 255.0f);
                    scratchRma[idx + 1] = 0;
                    scratchRma[idx + 2] = static_cast<uint8_t>(ao * 255.0f);
                    scratchRma[idx + 3] = 255;

                } else if (type == WorldMaterialType::WeatheredConcrete) {
                    float nMacro = fbmTileable(u, v, 4.0f, 4, 409u);
                    float nMid   = fbmTileable(u, v, 10.0f, 3, 457u);
                    float nPores = fbmTileable(u, v, 28.0f, 2, 503u);
                    float ridge  = std::fabs(nMid - 0.5f) * 2.0f;
                    float crack  = smoothstep(0.015f, 0.065f, ridge);
                    float pit    = (nPores < 0.22f) ? (nPores / 0.22f) : 1.0f;

                    float h = (0.55f * nMacro + 0.25f * pit + 0.20f * crack);
                    scratchHeight[y * W + x] = h;

                    float stain = 0.85f + 0.25f * nMacro;
                    float shade = (0.36f + 0.22f * nMacro) * (0.78f + 0.22f * pit) * (0.62f + 0.38f * crack);
                    scratchAlbedo[idx + 0] = static_cast<uint8_t>(clampf(shade * 0.97f * stain * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 1] = static_cast<uint8_t>(clampf(shade * 0.98f * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 2] = static_cast<uint8_t>(clampf(shade * 1.01f * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 3] = 255;

                    float rough = clampf(0.88f - 0.20f * nMacro + 0.06f * (1.0f - crack), 0.56f, 0.96f);
                    float ao = clampf((0.52f + 0.48f * pit) * (0.58f + 0.42f * crack), 0.0f, 1.0f);
                    scratchRma[idx + 0] = static_cast<uint8_t>(rough * 255.0f);
                    scratchRma[idx + 1] = 0;
                    scratchRma[idx + 2] = static_cast<uint8_t>(ao * 255.0f);
                    scratchRma[idx + 3] = 255;

                } else if (type == WorldMaterialType::RustedIronMetal) {
                    float nRust = fbmTileable(u, v, 6.0f, 4, 601u);
                    float nScratch = fbmTileable(u * 0.5f, v * 4.0f, 16.0f, 2, 709u);
                    float rustMask = smoothstep(0.45f, 0.72f, nRust);
                    float h = 0.5f + 0.35f * (1.0f - rustMask) + 0.15f * nScratch;
                    scratchHeight[y * W + x] = h;

                    Vec3 bareIron(0.40f, 0.43f, 0.48f);
                    Vec3 rustCol(0.28f, 0.13f, 0.07f);
                    Vec3 col = bareIron * (1.0f - rustMask) + rustCol * rustMask;
                    col = col * (0.82f + 0.34f * nScratch);

                    scratchAlbedo[idx + 0] = static_cast<uint8_t>(clampf(col.x * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 1] = static_cast<uint8_t>(clampf(col.y * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 2] = static_cast<uint8_t>(clampf(col.z * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 3] = 255;

                    float rough = clampf(0.28f + 0.58f * rustMask, 0.22f, 0.92f);
                    float metal = clampf(0.92f * (1.0f - rustMask), 0.0f, 1.0f);
                    scratchRma[idx + 0] = static_cast<uint8_t>(rough * 255.0f);
                    scratchRma[idx + 1] = static_cast<uint8_t>(metal * 255.0f);
                    scratchRma[idx + 2] = 225;
                    scratchRma[idx + 3] = 255;

                } else if (type == WorldMaterialType::AgedTimberWood) {
                    float warp = fbmTileable(u, v, 4.0f, 3, 809u) * 0.28f;
                    float ring = 0.5f + 0.5f * std::sin((u * 16.0f + warp * 8.0f) * 6.2831853f);
                    float fineFiber = fbmTileable(u * 8.0f, v * 0.5f, 16.0f, 2, 911u);
                    float plankU = std::fmod(u * 4.0f, 1.0f);
                    float seam = smoothstep(0.0f, 0.04f, plankU) * smoothstep(0.0f, 0.04f, 1.0f - plankU);
                    float plankTint = 0.88f + 0.24f * fbmTileable(std::floor(u * 4.0f) * 0.25f, v * 0.5f, 4.0f, 2, 953u);

                    float h = (0.55f * ring + 0.30f * fineFiber + 0.15f * seam);
                    scratchHeight[y * W + x] = h;

                    Vec3 darkWood(0.15f, 0.095f, 0.058f);
                    Vec3 lightWood(0.32f, 0.215f, 0.132f);
                    Vec3 col = (darkWood * (1.0f - ring * 0.7f - fineFiber * 0.3f) +
                                lightWood * (ring * 0.7f + fineFiber * 0.3f)) * plankTint * (0.65f + 0.35f * seam);

                    scratchAlbedo[idx + 0] = static_cast<uint8_t>(clampf(col.x * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 1] = static_cast<uint8_t>(clampf(col.y * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 2] = static_cast<uint8_t>(clampf(col.z * 255.0f, 0.0f, 255.0f));
                    scratchAlbedo[idx + 3] = 255;

                    float rough = clampf(0.72f - 0.18f * ring + 0.10f * (1.0f - seam), 0.45f, 0.88f);
                    float ao = clampf((0.72f + 0.28f * h) * (0.60f + 0.40f * seam), 0.0f, 1.0f);
                    scratchRma[idx + 0] = static_cast<uint8_t>(rough * 255.0f);
                    scratchRma[idx + 1] = 0;
                    scratchRma[idx + 2] = static_cast<uint8_t>(ao * 255.0f);
                    scratchRma[idx + 3] = 255;

                } else {
                    scratchHeight[y * W + x] = 0.5f;
                    scratchAlbedo[idx + 0] = 255;
                    scratchAlbedo[idx + 1] = 218;
                    scratchAlbedo[idx + 2] = 160;
                    scratchAlbedo[idx + 3] = 255;

                    scratchRma[idx + 0] = 36;
                    scratchRma[idx + 1] = 0;
                    scratchRma[idx + 2] = 255;
                    scratchRma[idx + 3] = 255;
                }
            }
        }

        float normalStrength = 2.4f;
        if (type == WorldMaterialType::DampEarthGround) normalStrength = 3.2f;
        else if (type == WorldMaterialType::WeatheredConcrete) normalStrength = 2.8f;
        else if (type == WorldMaterialType::RustedIronMetal) normalStrength = 2.1f;
        else if (type == WorldMaterialType::AgedTimberWood) normalStrength = 2.4f;

        buildNormalFromHeight(W, H, scratchHeight, normalStrength, scratchNormal);

        cAlb = resources.uploadTextureRGBA8(keyAlb, W, H, scratchAlbedo.data(), aniso, true);
        cNrm = resources.uploadTextureRGBA8(keyNrm, W, H, scratchNormal.data(), aniso, true);
        cRma = resources.uploadTextureRGBA8(keyRma, W, H, scratchRma.data(), aniso, true);

        dst.albedoTex     = cAlb ? cAlb->id : 0;
        dst.normalTex     = cNrm ? cNrm->id : 0;
        dst.roughMetalTex = cRma ? cRma->id : 0;
    }

public:
    bool initialize(const gles::Capabilities& caps, bool enableAnisotropy, ResourceManager& resources) {
        if (initialized) return true;

        float aniso = (enableAnisotropy && caps.textureFilterAnisotropic) ? std::min(4.0f, caps.maxAnisotropy) : 1.0f;
        appliedAnisotropy = aniso;

        materials[0].base.baseColor = Vec3(0.95f, 0.92f, 0.88f);
        materials[0].base.ambientStrength = 0.36f;
        materials[0].base.diffuseStrength = 0.78f;
        materials[0].base.specularStrength = 0.32f;
        materials[0].base.shininess = 32.0f;
        materials[0].uvTiling = 18.0f;
        materials[0].normalStrength = 1.0f;

        materials[1].base.baseColor = Vec3(0.90f, 0.91f, 0.93f);
        materials[1].base.ambientStrength = 0.36f;
        materials[1].base.diffuseStrength = 0.78f;
        materials[1].base.specularStrength = 0.16f;
        materials[1].base.shininess = 14.0f;
        materials[1].uvTiling = 2.5f;
        materials[1].normalStrength = 1.0f;

        materials[2].base.baseColor = Vec3(0.94f, 0.94f, 0.96f);
        materials[2].base.ambientStrength = 0.32f;
        materials[2].base.diffuseStrength = 0.65f;
        materials[2].base.specularStrength = 0.92f;
        materials[2].base.shininess = 64.0f;
        materials[2].uvTiling = 2.0f;
        materials[2].normalStrength = 0.95f;

        materials[3].base.baseColor = Vec3(0.94f, 0.89f, 0.84f);
        materials[3].base.ambientStrength = 0.35f;
        materials[3].base.diffuseStrength = 0.78f;
        materials[3].base.specularStrength = 0.26f;
        materials[3].base.shininess = 22.0f;
        materials[3].uvTiling = 2.0f;
        materials[3].normalStrength = 0.95f;

        materials[4].base.baseColor = Vec3(1.00f, 0.84f, 0.56f);
        materials[4].base.ambientStrength = 0.42f;
        materials[4].base.diffuseStrength = 0.42f;
        materials[4].base.specularStrength = 0.55f;
        materials[4].base.shininess = 32.0f;
        materials[4].base.emissiveColor = Vec3(1.00f, 0.74f, 0.38f);
        materials[4].base.emissiveIntensity = 1.75f;
        materials[4].uvTiling = 1.0f;
        materials[4].normalStrength = 0.0f;

        // Allocate reusable CPU scratch buffers ONCE across all 5 materials, then release immediately
        {
            const int W = 256, H = 256;
            std::vector<uint8_t> scratchAlbedo(W * H * 4);
            std::vector<uint8_t> scratchRma(W * H * 4);
            std::vector<uint8_t> scratchNormal(W * H * 4);
            std::vector<float> scratchHeight(W * H);

            for (int i = 0; i < 5; ++i) {
                generateOrFetchCachedTextures(
                    static_cast<WorldMaterialType>(i),
                    aniso,
                    resources,
                    scratchAlbedo,
                    scratchRma,
                    scratchNormal,
                    scratchHeight
                );
                if (!materials[i].albedoTex || !materials[i].normalTex || !materials[i].roughMetalTex) {
                    return false;
                }
            }
        }

        initialized = true;
        return true;
    }

    void syncAnisotropy(const gles::Capabilities& caps, bool enableAnisotropy, ResourceManager& resources) {
        if (!initialized) return;
        float aniso = (enableAnisotropy && caps.textureFilterAnisotropic) ? std::min(4.0f, caps.maxAnisotropy) : 1.0f;
        if (std::fabs(aniso - appliedAnisotropy) < 0.01f) return;
        appliedAnisotropy = aniso;
        resources.updateAllTextureAnisotropy(aniso);
    }

    const PBRSurfaceMaterial& getMaterial(WorldMaterialType type) const {
        return materials[static_cast<int>(type)];
    }

    void bindMaterial(
        WorldMaterialType type,
        GLint uAlbedoLoc,
        GLint uNormalLoc,
        GLint uRoughMetalLoc,
        GLint uUvTilingLoc,
        GLint uNormalStrengthLoc,
        GLStateCache* stateCache = nullptr
    ) const {
        const PBRSurfaceMaterial& mat = materials[static_cast<int>(type)];

        if (stateCache) {
            stateCache->bindTexture2D(0, mat.albedoTex);
            stateCache->bindTexture2D(1, mat.normalTex);
            stateCache->bindTexture2D(2, mat.roughMetalTex);
        } else {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, mat.albedoTex);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, mat.normalTex);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, mat.roughMetalTex);
        }
        if (uAlbedoLoc >= 0) glUniform1i(uAlbedoLoc, 0);
        if (uNormalLoc >= 0) glUniform1i(uNormalLoc, 1);
        if (uRoughMetalLoc >= 0) glUniform1i(uRoughMetalLoc, 2);

        if (uUvTilingLoc >= 0) glUniform1f(uUvTilingLoc, mat.uvTiling);
        if (uNormalStrengthLoc >= 0) glUniform1f(uNormalStrengthLoc, mat.normalStrength);
    }

    void shutdown() {
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        // GPU texture handles are owned & freed by ResourceManager::shutdown()
        for (int i = 0; i < 5; ++i) {
            materials[i].albedoTex = 0;
            materials[i].normalTex = 0;
            materials[i].roughMetalTex = 0;
        }
        initialized = false;
    }
};

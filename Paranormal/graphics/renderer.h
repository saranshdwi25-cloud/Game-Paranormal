#pragma once

#include <GLES3/gl3.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "openGLES.h"
#include "gl_state_cache.h"
#include "math3d.h"
#include "graphics_config.h"
#include "graphics_presets.h"
#include "graphics_manager.h"
#include "skybox.h"
#include "lighting.h"
#include "material_system.h"
#include "shadow_system.h"
#include "post_processing.h"
#include "text_renderer.h"
#include "ui.h"

#include "../Core/ResourceManager.h"
#include "../Core/pause_system.h"
#include "../Core/profiler.h"
#include "../Core/adaptive_quality.h"
#include "../World/21st_street/scene_geometry.h"
#include "../World/21st_street/systems/electricity_system.h"
#include "../player/controller.h"
#include "../player/touch.h"
#include "../player/interaction.h"
#include "../hunting_gadgets/emf_metre/emf.h"
#include "../hunting_gadgets/ir_thermometer/ir_thermometer.h"
#include "../hunting_gadgets/uv_light/uv_light.h"
#include "../hunting_gadgets/dots_projector/dots_projector.h"
#include "../ghosts/ghost_manager.h"

struct FrustumPlanes {
    Vec4 planes[6];

    static FrustumPlanes fromViewProj(const Mat4& m) {
        FrustumPlanes f;
        Vec4 r0(m.m[0], m.m[4], m.m[8],  m.m[12]);
        Vec4 r1(m.m[1], m.m[5], m.m[9],  m.m[13]);
        Vec4 r2(m.m[2], m.m[6], m.m[10], m.m[14]);
        Vec4 r3(m.m[3], m.m[7], m.m[11], m.m[15]);

        auto makePlane = [](float x, float y, float z, float w) -> Vec4 {
            float invLen = 1.0f / std::max(std::sqrt(x * x + y * y + z * z), 0.00001f);
            return Vec4(x * invLen, y * invLen, z * invLen, w * invLen);
        };

        f.planes[0] = makePlane(r3.x + r0.x, r3.y + r0.y, r3.z + r0.z, r3.w + r0.w);
        f.planes[1] = makePlane(r3.x - r0.x, r3.y - r0.y, r3.z - r0.z, r3.w - r0.w);
        f.planes[2] = makePlane(r3.x + r1.x, r3.y + r1.y, r3.z + r1.z, r3.w + r1.w);
        f.planes[3] = makePlane(r3.x - r1.x, r3.y - r1.y, r3.z - r1.z, r3.w - r1.w);
        f.planes[4] = makePlane(r3.x + r2.x, r3.y + r2.y, r3.z + r2.z, r3.w + r2.w);
        f.planes[5] = makePlane(r3.x - r2.x, r3.y - r2.y, r3.z - r2.z, r3.w - r2.w);
        return f;
    }

    bool intersectsSphere(const Vec3& center, float radius) const {
        for (int i = 0; i < 6; ++i) {
            float dist = planes[i].x * center.x + planes[i].y * center.y + planes[i].z * center.z + planes[i].w;
            if (dist < -radius) {
                return false;
            }
        }
        return true;
    }
};

class Renderer {
private:
    GLuint worldProgram = 0;

    GLint uViewProjLoc = -1;
    GLint uModelLoc = -1;
    GLint uLightViewProjLoc = -1;
    GLint uUseInstancingLoc = -1;
    GLint uCameraPosLoc = -1;

    GLint uBaseColorLoc = -1;
    GLint uLightingParamsLoc = -1;
    GLint uSurfaceParamsLoc = -1;
    GLint uEmissiveLoc = -1;
    GLint uAlbedoTexLoc = -1;
    GLint uNormalTexLoc = -1;
    GLint uRoughMetalTexLoc = -1;
    GLint uUvTilingLoc = -1;
    GLint uNormalStrengthLoc = -1;
    GLint uMaterialQualityLoc = -1;

    GLint uLightDirLoc = -1;
    GLint uLightColorLoc = -1;
    GLint uSkyAmbientLoc = -1;
    GLint uGroundAmbientLoc = -1;
    GLint uFlashPosLoc = -1;
    GLint uFlashDirLoc = -1;
    GLint uFlashColorLoc = -1;
    GLint uFlashParamsLoc = -1;
    GLint uPointPosArrayLoc = -1;
    GLint uPointColorArrayLoc = -1;
    GLint uActiveLightCountLoc = -1;

    GLint uShadowMapLoc = -1;
    GLint uShadowParamsLoc = -1;
    GLint uFogColorLoc = -1;
    GLint uFogParamsLoc = -1;

    gles::Capabilities caps;
    gles::GpuTimer gpuTimer;
    GLStateCache stateCache;
    ResourceManager resourceManager;
    GraphicsManager graphicsManager;
    EngineProfiler profiler;
    AdaptiveResolutionController adaptiveRes;

    SkyboxRenderer skybox;
    LightingSystem lighting;
    WorldMaterialLibrary worldMaterials;
    ShadowSystem shadowSystem;
    PostProcessingPipeline postProcess;
    TextRenderer textRenderer;
    UIRenderer uiRenderer;

    float fovRadians = 1.04719755f;
    float aspect = 1600.0f / 720.0f;
    float elapsedTime = 0.0f;
    int viewportWidth = 1600;
    int viewportHeight = 720;
    bool showTextDiagnosticOverlay = false;
    Mat4 viewProj = Mat4::identity();

    static Vec3 transformPoint(const Mat4& m, const Vec3& p) {
        return Vec3(
            m.m[0] * p.x + m.m[4] * p.y + m.m[8]  * p.z + m.m[12],
            m.m[1] * p.x + m.m[5] * p.y + m.m[9]  * p.z + m.m[13],
            m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]
        );
    }

    Mat4 resolveBatchModel(const WorldRenderData& sceneData, const StreetMaterialBatch& batch) const {
        if (batch.dynamicTransformIndex >= 0 &&
            sceneData.dynamicTransforms != nullptr &&
            static_cast<size_t>(batch.dynamicTransformIndex) < sceneData.dynamicTransformCount) {
            return multiply(sceneData.worldTransform, sceneData.dynamicTransforms[batch.dynamicTransformIndex]);
        }
        return sceneData.worldTransform;
    }

    void drawInstancedPrototypes(const FrustumPlanes* frustum) {
        const auto& protos = resourceManager.getAllPrototypes();
        if (protos.empty()) return;

        const GraphicsConfig& config = graphicsManager.getConfig();
        const float normalScale = config.normalMappingEnabled ? 1.0f : 0.0f;
        FrameCounters& cnt = profiler.counters();
        ResourceStats& rstats = resourceManager.getStats();

        if (uUseInstancingLoc >= 0) glUniform1f(uUseInstancingLoc, 1.0f);

        WorldMaterialType lastMat = static_cast<WorldMaterialType>(-1);
        for (const auto& kv : protos) {
            const CachedMeshPrototype& p = kv.second;
            if (!p.vao || p.indexCount == 0 || p.instanceCount == 0) continue;

            if (frustum != nullptr && !frustum->intersectsSphere(p.worldBoundsCenter, p.worldBoundsRadius)) {
                ++cnt.culledBatches;
                continue;
            }

            WorldMaterialType mType = static_cast<WorldMaterialType>(p.materialType);
            const PBRSurfaceMaterial& mat = worldMaterials.getMaterial(mType);

            if (mType != lastMat) {
                lighting.applyMaterial(mat.base, uBaseColorLoc, uLightingParamsLoc, uSurfaceParamsLoc, uEmissiveLoc, false);
                worldMaterials.bindMaterial(mType, uAlbedoTexLoc, uNormalTexLoc, uRoughMetalTexLoc, uUvTilingLoc, -1, &stateCache);
                if (uNormalStrengthLoc >= 0) {
                    glUniform1f(uNormalStrengthLoc, mat.normalStrength * normalScale);
                }
                lastMat = mType;
                cnt.textureSwitches += 3;
            }

            stateCache.bindVertexArray(p.vao);
            glDrawElementsInstanced(
                GL_TRIANGLES,
                static_cast<GLsizei>(p.indexCount),
                GL_UNSIGNED_INT,
                nullptr,
                static_cast<GLsizei>(p.instanceCount)
            );

            ++cnt.visibleBatches;
            ++cnt.drawCalls;
            ++rstats.instancedDrawCalls;
            rstats.instancedObjectCount += p.instanceCount;
            cnt.triangles += (p.indexCount / 3) * p.instanceCount;
        }

        if (uUseInstancingLoc >= 0) glUniform1f(uUseInstancingLoc, 0.0f);
        stateCache.bindVertexArray(0);
    }

    void drawSceneBatches(const WorldRenderData& sceneData, bool shadowPassOnly, const FrustumPlanes* frustum) {
        if (!sceneData.vao || sceneData.batches == nullptr || sceneData.batchCount == 0) return;

        const GraphicsConfig& config = graphicsManager.getConfig();
        size_t indexSizeBytes = (sceneData.indexType == GL_UNSIGNED_SHORT) ? sizeof(uint16_t) : sizeof(uint32_t);
        const float normalScale = config.normalMappingEnabled ? 1.0f : 0.0f;
        FrameCounters& cnt = profiler.counters();

        stateCache.bindVertexArray(sceneData.vao);

        if (shadowPassOnly) {
            for (size_t i = 0; i < sceneData.batchCount; ++i) {
                const StreetMaterialBatch& batch = sceneData.batches[i];
                if (!batch.castsShadow || batch.indexCount == 0) continue;

                Mat4 model = resolveBatchModel(sceneData, batch);
                if (batch.boundsRadius > 0.0f) {
                    Vec3 worldCenter = transformPoint(model, batch.boundsCenter);
                    if (!shadowSystem.intersectsShadowVolume(worldCenter, batch.boundsRadius)) {
                        ++cnt.shadowCulled;
                        continue;
                    }
                }

                shadowSystem.setObjectModelMatrix(model);
                glDrawElements(
                    GL_TRIANGLES,
                    static_cast<GLsizei>(batch.indexCount),
                    sceneData.indexType,
                    reinterpret_cast<const void*>(static_cast<uintptr_t>(batch.indexOffset) * indexSizeBytes)
                );
                ++cnt.shadowDraws;
                ++cnt.drawCalls;
                cnt.triangles += batch.indexCount / 3;
            }
            stateCache.bindVertexArray(0);
            return;
        }

        if (uUseInstancingLoc >= 0) glUniform1f(uUseInstancingLoc, 0.0f);
        WorldMaterialType lastBoundMaterial = static_cast<WorldMaterialType>(-1);
        bool lastSuppressEmissive = false;
        Mat4 lastModel = Mat4::identity();
        bool hasLastModel = false;

        for (size_t i = 0; i < sceneData.batchCount; ++i) {
            const StreetMaterialBatch& batch = sceneData.batches[i];
            if (batch.indexCount == 0) continue;

            Mat4 model = resolveBatchModel(sceneData, batch);

            if (frustum != nullptr && batch.boundsRadius > 0.0f) {
                Vec3 worldCenter = transformPoint(model, batch.boundsCenter);
                if (!frustum->intersectsSphere(worldCenter, batch.boundsRadius)) {
                    ++cnt.culledBatches;
                    continue;
                }
            }

            ++cnt.visibleBatches;
            if (!hasLastModel || std::memcmp(lastModel.m, model.m, sizeof(model.m)) != 0) {
                if (uModelLoc >= 0) glUniformMatrix4fv(uModelLoc, 1, GL_FALSE, model.m);
                lastModel = model;
                hasLastModel = true;
            }

            bool suppressEmissive = false;
            if (batch.forceUnlitEmissive && batch.lightFixtureIndex >= 0) {
                if (sceneData.fixturePoweredFlags != nullptr &&
                    static_cast<size_t>(batch.lightFixtureIndex) < sceneData.fixtureCount) {
                    suppressEmissive = (sceneData.fixturePoweredFlags[batch.lightFixtureIndex] == 0);
                } else {
                    suppressEmissive = true;
                }
            }

            const PBRSurfaceMaterial& mat = worldMaterials.getMaterial(batch.material);
            if (batch.material != lastBoundMaterial || suppressEmissive != lastSuppressEmissive) {
                lighting.applyMaterial(mat.base, uBaseColorLoc, uLightingParamsLoc, uSurfaceParamsLoc, uEmissiveLoc, suppressEmissive);
                lastSuppressEmissive = suppressEmissive;
            }

            if (batch.material != lastBoundMaterial) {
                worldMaterials.bindMaterial(
                    batch.material,
                    uAlbedoTexLoc,
                    uNormalTexLoc,
                    uRoughMetalTexLoc,
                    uUvTilingLoc,
                    -1,
                    &stateCache
                );
                if (uNormalStrengthLoc >= 0) {
                    glUniform1f(uNormalStrengthLoc, mat.normalStrength * normalScale);
                }
                lastBoundMaterial = batch.material;
                cnt.textureSwitches += 3;
            }

            glDrawElements(
                GL_TRIANGLES,
                static_cast<GLsizei>(batch.indexCount),
                sceneData.indexType,
                reinterpret_cast<const void*>(static_cast<uintptr_t>(batch.indexOffset) * indexSizeBytes)
            );
            ++cnt.drawCalls;
            cnt.triangles += batch.indexCount / 3;
        }

        stateCache.bindVertexArray(0);
    }

    void renderPerformanceOverlay() {
#ifndef NDEBUG
        const GraphicsConfig& config = graphicsManager.getConfig();
        if (!config.showPerformanceOverlay) return;

        const float w = static_cast<float>(viewportWidth > 0 ? viewportWidth : 1600);
        const float h = static_cast<float>(viewportHeight > 0 ? viewportHeight : 720);
        const float scale = h / 720.0f;

        textRenderer.setViewport(w, h);
        textRenderer.begin();

        float rightX = w - 28.0f * scale;
        float topY = 96.0f * scale;
        float lineStep = 22.0f * scale;
        float txtScale = 0.54f * scale;

        const FrameTimingsMs& t = profiler.getLastTimings();
        const FrameCounters& c = profiler.getLastCounters();
        const ResourceStats& rs = resourceManager.getStats();

        char line1[96];
        if (t.gpuFrameMs >= 0.0f) {
            std::snprintf(line1, sizeof(line1), "FPS: %.1f (1%% LOW %.1f) | CPU %.2f MS | GPU %.2f MS",
                          static_cast<double>(profiler.getRollingAvgFps()),
                          static_cast<double>(profiler.getRolling1PercentLowFps()),
                          static_cast<double>(t.cpuFrameMs),
                          static_cast<double>(t.gpuFrameMs));
        } else {
            std::snprintf(line1, sizeof(line1), "FPS: %.1f (1%% LOW %.1f) | FRAME %.2f MS",
                          static_cast<double>(profiler.getRollingAvgFps()),
                          static_cast<double>(profiler.getRolling1PercentLowFps()),
                          static_cast<double>(profiler.getRollingAvgFrameMs()));
        }

        char line2[96];
        std::snprintf(line2, sizeof(line2), "PRESET: %s | RES: %dx%d | AA: %s",
                      config.getQualityName(),
                      postProcess.getInternalWidth(),
                      postProcess.getInternalHeight(),
                      postProcess.getAA().getActiveModeName());

        char line3[96];
        std::snprintf(line3, sizeof(line3), "DRAWS: %u (INST %u/%u OBJ) | TRIS: %u | CULLED: %u",
                      c.drawCalls, rs.instancedDrawCalls, rs.instancedObjectCount, c.triangles, c.culledBatches);

        char line4[96];
        std::snprintf(line4, sizeof(line4), "TEX: %u | PROTOS: %u | HITS: %u | FRAME UPLOAD: %zu B",
                      rs.textureCreationCount,
                      rs.modelPrototypeCount,
                      rs.cacheHits,
                      textRenderer.getLastFrameUploadBytes());

        textRenderer.drawText(line1, rightX, topY + lineStep * 0.0f, txtScale, 0.55f, 0.96f, 0.72f, 0.95f, TextAlign::Right, false);
        textRenderer.drawText(line2, rightX, topY + lineStep * 1.0f, txtScale, 0.78f, 0.90f, 1.00f, 0.92f, TextAlign::Right, false);
        textRenderer.drawText(line3, rightX, topY + lineStep * 2.0f, txtScale, 0.78f, 0.90f, 1.00f, 0.92f, TextAlign::Right, false);
        textRenderer.drawText(line4, rightX, topY + lineStep * 3.0f, txtScale, 0.68f, 0.94f, 0.88f, 0.92f, TextAlign::Right, false);

        textRenderer.end();
#endif
    }

public:
    const gles::Capabilities& getCapabilities() const { return caps; }
    GraphicsConfig& getConfig() { return graphicsManager.getConfig(); }
    const GraphicsConfig& getConfig() const { return graphicsManager.getConfig(); }
    QualityPreset getActiveQualityPreset() const { return graphicsManager.getActivePreset(); }
    ResourceManager& getResourceManager() { return resourceManager; }
    const ResourceManager& getResourceManager() const { return resourceManager; }
    bool areContextResourcesValid() const { return worldProgram != 0 && glIsProgram(worldProgram) == GL_TRUE; }
    EngineProfiler& getProfiler() { return profiler; }
    const EngineProfiler& getProfiler() const { return profiler; }
    AdaptiveResolutionController& getAdaptiveResolution() { return adaptiveRes; }

    void setQualityPreset(QualityPreset preset) {
        if (graphicsManager.getActivePreset() == preset) return;
        graphicsManager.applyPreset(preset, caps);
    }

    void cycleQualityPreset() {
        int next = (static_cast<int>(graphicsManager.getActivePreset()) + 1) % 4;
        setQualityPreset(static_cast<QualityPreset>(next));
    }

    void setAtmospherePreset(AtmospherePreset preset) {
        graphicsManager.setAtmospherePreset(preset);
    }

    void setPerformanceOverlayEnabled(bool enabled) {
        graphicsManager.setPerformanceOverlayEnabled(enabled);
    }

    void togglePerformanceOverlay() {
        graphicsManager.togglePerformanceOverlay();
    }

    void toggleTextDiagnosticOverlay() {
        showTextDiagnosticOverlay = !showTextDiagnosticOverlay;
    }

    bool exportProfileReport(const char* filepath = "profile_report.txt") const {
        return profiler.exportReport(
            filepath,
            graphicsManager.getConfig().getQualityName(),
            postProcess.getInternalWidth(),
            postProcess.getInternalHeight()
        );
    }

    bool initialize(int initialWidth = 1600, int initialHeight = 720, QualityPreset initialQuality = QualityPreset::Medium) {
        viewportWidth = initialWidth > 0 ? initialWidth : 1600;
        viewportHeight = initialHeight > 0 ? initialHeight : 720;

        if (!gles::queryAndValidateCapabilities(caps)) {
            return false;
        }

#ifndef NDEBUG
        gpuTimer.initialize(caps.disjointTimerQuerySupported);
#else
        gpuTimer.initialize(false);
#endif
        graphicsManager.initialize(initialQuality, caps);
        const GraphicsConfig& config = graphicsManager.getConfig();

        const char* worldVS =
            "#version 300 es\n"
            "layout(location = 0) in vec3 aPosition;\n"
            "layout(location = 1) in vec3 aNormal;\n"
            "layout(location = 2) in vec3 aTangent;\n"
            "layout(location = 3) in vec2 aTexCoord;\n"
            "layout(location = 4) in vec4 aInstCol0;\n"
            "layout(location = 5) in vec4 aInstCol1;\n"
            "layout(location = 6) in vec4 aInstCol2;\n"
            "layout(location = 7) in vec4 aInstCol3;\n"
            "uniform mat4 uViewProj;\n"
            "uniform mat4 uModel;\n"
            "uniform mat4 uLightViewProj;\n"
            "uniform float uUseInstancing;\n"
            "out highp vec3 vWorldPos;\n"
            "out vec3 vWorldNormal;\n"
            "out vec3 vWorldTangent;\n"
            "out vec2 vTexCoord;\n"
            "out highp vec4 vShadowCoord;\n"
            "void main() {\n"
            "    mat4 modelMat = (uUseInstancing > 0.5) ? mat4(aInstCol0, aInstCol1, aInstCol2, aInstCol3) : uModel;\n"
            "    vec4 worldPos = modelMat * vec4(aPosition, 1.0);\n"
            "    vWorldPos = worldPos.xyz;\n"
            "    vWorldNormal = mat3(modelMat) * aNormal;\n"
            "    vWorldTangent = mat3(modelMat) * aTangent;\n"
            "    vTexCoord = aTexCoord;\n"
            "    vShadowCoord = uLightViewProj * worldPos;\n"
            "    gl_Position = uViewProj * worldPos;\n"
            "}\n";

        const char* worldFS =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in highp vec3 vWorldPos;\n"
            "in vec3 vWorldNormal;\n"
            "in vec3 vWorldTangent;\n"
            "in vec2 vTexCoord;\n"
            "in highp vec4 vShadowCoord;\n"
            "\n"
            "uniform vec3 uCameraPos;\n"
            "uniform vec4 uBaseColor;\n"
            "uniform vec2 uLightingParams;\n"
            "uniform vec2 uSurfaceParams;\n"
            "uniform vec4 uEmissive;\n"
            "uniform vec3 uMaterialQuality;\n"
            "\n"
            "uniform sampler2D uAlbedoTex;\n"
            "uniform sampler2D uNormalTex;\n"
            "uniform sampler2D uRoughMetalTex;\n"
            "uniform float uUvTiling;\n"
            "uniform float uNormalStrength;\n"
            "\n"
            "uniform vec3 uLightDir;\n"
            "uniform vec3 uLightColor;\n"
            "uniform vec3 uSkyAmbient;\n"
            "uniform vec3 uGroundAmbient;\n"
            "\n"
            "uniform vec3 uFlashPos;\n"
            "uniform vec3 uFlashDir;\n"
            "uniform vec3 uFlashColor;\n"
            "uniform vec3 uFlashParams;\n"
            "\n"
            "uniform vec4 uPointPos[6];\n"
            "uniform vec3 uPointColor[6];\n"
            "uniform int uActiveLightCount;\n"
            "\n"
            "uniform mediump sampler2DShadow uShadowMap;\n"
            "uniform vec4 uShadowParams;\n"
            "\n"
            "uniform vec3 uFogColor;\n"
            "uniform vec4 uFogParams;\n"
            "\n"
            "out vec4 fragColor;\n"
            "\n"
            "float computeShadow(highp vec4 shadowCoord, float ndotl) {\n"
            "    if (uShadowParams.x < 0.5) return 1.0;\n"
            "    highp vec3 proj = shadowCoord.xyz / shadowCoord.w;\n"
            "    proj = proj * 0.5 + 0.5;\n"
            "    if (proj.x < 0.002 || proj.x > 0.998 || proj.y < 0.002 || proj.y > 0.998 || proj.z > 1.0) {\n"
            "        return 1.0;\n"
            "    }\n"
            "    float bias = max(uShadowParams.y * (1.0 - ndotl), uShadowParams.y * 0.35);\n"
            "    highp float refDepth = proj.z - bias;\n"
            "    float texel = uShadowParams.z;\n"
            "\n"
            "    if (uShadowParams.w < 0.5) {\n"
            "        return texture(uShadowMap, vec3(proj.xy, refDepth));\n"
            "    } else if (uShadowParams.w < 1.5) {\n"
            "        float s = 0.0;\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2(-0.5, -0.5) * texel, refDepth));\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2( 0.5, -0.5) * texel, refDepth));\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2(-0.5,  0.5) * texel, refDepth));\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2( 0.5,  0.5) * texel, refDepth));\n"
            "        return s * 0.25;\n"
            "    } else {\n"
            "        float s = texture(uShadowMap, vec3(proj.xy, refDepth));\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2(-0.85, -0.35) * texel, refDepth));\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2( 0.35, -0.85) * texel, refDepth));\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2( 0.85,  0.35) * texel, refDepth));\n"
            "        s += texture(uShadowMap, vec3(proj.xy + vec2(-0.35,  0.85) * texel, refDepth));\n"
            "        return s * 0.20;\n"
            "    }\n"
            "}\n"
            "\n"
            "void main() {\n"
            "    vec2 uv = vTexCoord * uUvTiling;\n"
            "    vec3 texAlbedo = texture(uAlbedoTex, uv).rgb;\n"
            "    vec3 albedoLinear = (texAlbedo * texAlbedo) * uBaseColor.rgb;\n"
            "\n"
            "    vec3 rma = texture(uRoughMetalTex, uv).rgb;\n"
            "    float roughness = clamp(rma.r, 0.08, 0.98);\n"
            "    float metallic = rma.g;\n"
            "    float ao = mix(1.0, rma.b, uMaterialQuality.y);\n"
            "\n"
            "    vec3 Ngeom = normalize(vWorldNormal);\n"
            "    vec3 N = Ngeom;\n"
            "    if (uNormalStrength > 0.01) {\n"
            "        vec3 T = normalize(vWorldTangent - Ngeom * dot(vWorldTangent, Ngeom));\n"
            "        vec3 B = cross(Ngeom, T);\n"
            "        vec3 mapN = texture(uNormalTex, uv).xyz * 2.0 - 1.0;\n"
            "        mapN.xy *= uNormalStrength;\n"
            "        N = normalize(T * mapN.x + B * mapN.y + Ngeom * mapN.z);\n"
            "    }\n"
            "\n"
            "    vec3 V = normalize(uCameraPos - vWorldPos);\n"
            "    float shininess = mix(96.0, 6.0, roughness * roughness);\n"
            "    float specWeight = mix(uSurfaceParams.x, 1.0, metallic) * (1.05 - roughness * 0.75) * uMaterialQuality.x;\n"
            "    vec3 specTint = mix(vec3(1.0), albedoLinear, metallic);\n"
            "    vec3 diffuseAlbedo = albedoLinear * (1.0 - metallic * 0.85);\n"
            "\n"
            "    float hemiFactor = N.y * 0.5 + 0.5;\n"
            "    vec3 ambient = mix(uGroundAmbient, uSkyAmbient, hemiFactor) * uLightingParams.x * ao;\n"
            "\n"
            "    vec3 L = normalize(uLightDir);\n"
            "    float NdotL = max(dot(N, L), 0.0);\n"
            "    float shadow = computeShadow(vShadowCoord, max(dot(Ngeom, L), 0.0));\n"
            "    vec3 H = normalize(L + V);\n"
            "    float specMoon = (specWeight > 0.001) ? (pow(max(dot(N, H), 0.0), shininess) * specWeight) : 0.0;\n"
            "    vec3 directMoon = (diffuseAlbedo * (uLightingParams.y * NdotL) + specTint * specMoon) * uLightColor * shadow;\n"
            "\n"
            "    vec3 directFlash = vec3(0.0);\n"
            "    vec3 toFrag = vWorldPos - uFlashPos;\n"
            "    float flashDist = length(toFrag);\n"
            "    if (flashDist < uFlashParams.z) {\n"
            "        vec3 Lflash = -toFrag / max(flashDist, 0.0001);\n"
            "        float spotCos = dot(-Lflash, normalize(uFlashDir));\n"
            "        if (spotCos > uFlashParams.y) {\n"
            "            float spotCone = smoothstep(uFlashParams.y, uFlashParams.x, spotCos);\n"
            "            float flashAtten = 1.0 - (flashDist / uFlashParams.z);\n"
            "            flashAtten = flashAtten * flashAtten * spotCone;\n"
            "            float NdotF = max(dot(N, Lflash), 0.0);\n"
            "            float specFlash = 0.0;\n"
            "            if (specWeight > 0.001) {\n"
            "                vec3 Hflash = normalize(Lflash + V);\n"
            "                specFlash = pow(max(dot(N, Hflash), 0.0), shininess) * specWeight;\n"
            "            }\n"
            "            directFlash = (diffuseAlbedo * NdotF + specTint * specFlash) * uFlashColor * flashAtten;\n"
            "        }\n"
            "    }\n"
            "\n"
            "    vec3 directPoints = vec3(0.0);\n"
            "    for (int i = 0; i < 6; ++i) {\n"
            "        if (i >= uActiveLightCount) break;\n"
            "        float radius = uPointPos[i].w;\n"
            "        if (radius <= 0.01) continue;\n"
            "        vec3 toLight = uPointPos[i].xyz - vWorldPos;\n"
            "        float distSq = dot(toLight, toLight);\n"
            "        if (distSq < radius * radius) {\n"
            "            float invDist = inversesqrt(max(distSq, 1.0e-8));\n"
            "            float dist = distSq * invDist;\n"
            "            vec3 Lpt = toLight * invDist;\n"
            "            float atten = 1.0 - (dist / radius);\n"
            "            atten = atten * atten;\n"
            "            float NdotP = max(dot(N, Lpt), 0.0);\n"
            "            float specPt = 0.0;\n"
            "            if (specWeight > 0.001) {\n"
            "                vec3 Hpt = normalize(Lpt + V);\n"
            "                specPt = pow(max(dot(N, Hpt), 0.0), shininess) * specWeight;\n"
            "            }\n"
            "            directPoints += (diffuseAlbedo * NdotP + specTint * specPt) * uPointColor[i] * atten;\n"
            "        }\n"
            "    }\n"
            "\n"
            "    vec3 rim = vec3(0.0);\n"
            "    if (uMaterialQuality.x > 0.5) {\n"
            "        float oneMinusNdotV = 1.0 - max(dot(N, V), 0.0);\n"
            "        float fresnel2 = oneMinusNdotV * oneMinusNdotV;\n"
            "        float fresnel = (fresnel2 * fresnel2) * (0.14 * (1.0 - roughness));\n"
            "        rim = uSkyAmbient * fresnel;\n"
            "    }\n"
            "\n"
            "    vec3 emissive = uEmissive.rgb * uEmissive.a;\n"
            "    vec3 litLinear = diffuseAlbedo * ambient + directMoon + directFlash + directPoints + rim + emissive;\n"
            "\n"
            "    float camDist = length(vWorldPos - uCameraPos);\n"
            "    float distNorm = clamp((camDist - uFogParams.y) / max(uFogParams.z - uFogParams.y, 1.0), 0.0, 1.0);\n"
            "    float fogFactor = distNorm * 0.65;\n"
            "    if (uFogParams.w > 0.001 && uMaterialQuality.z > 0.5) {\n"
            "        float expFog = 1.0 - exp(-camDist * uFogParams.x);\n"
            "        float heightFactor = exp(-max(vWorldPos.y, 0.0) * uFogParams.w);\n"
            "        fogFactor = clamp(max(distNorm * 0.65, expFog) * heightFactor, 0.0, 1.0);\n"
            "    }\n"
            "\n"
            "    vec3 finalLinear = mix(litLinear, uFogColor, fogFactor);\n"
            "    fragColor = vec4(finalLinear, uBaseColor.a);\n"
            "}\n";

        worldProgram = resourceManager.getOrCreateShaderProgram("HorrorWorld_ES3", worldVS, worldFS, "HorrorWorld_ES3");
        if (!worldProgram) return false;

        uViewProjLoc         = glGetUniformLocation(worldProgram, "uViewProj");
        uModelLoc            = glGetUniformLocation(worldProgram, "uModel");
        uLightViewProjLoc    = glGetUniformLocation(worldProgram, "uLightViewProj");
        uUseInstancingLoc    = glGetUniformLocation(worldProgram, "uUseInstancing");
        uCameraPosLoc        = glGetUniformLocation(worldProgram, "uCameraPos");

        uBaseColorLoc        = glGetUniformLocation(worldProgram, "uBaseColor");
        uLightingParamsLoc   = glGetUniformLocation(worldProgram, "uLightingParams");
        uSurfaceParamsLoc    = glGetUniformLocation(worldProgram, "uSurfaceParams");
        uEmissiveLoc         = glGetUniformLocation(worldProgram, "uEmissive");
        uMaterialQualityLoc  = glGetUniformLocation(worldProgram, "uMaterialQuality");
        uAlbedoTexLoc        = glGetUniformLocation(worldProgram, "uAlbedoTex");
        uNormalTexLoc        = glGetUniformLocation(worldProgram, "uNormalTex");
        uRoughMetalTexLoc    = glGetUniformLocation(worldProgram, "uRoughMetalTex");
        uUvTilingLoc         = glGetUniformLocation(worldProgram, "uUvTiling");
        uNormalStrengthLoc   = glGetUniformLocation(worldProgram, "uNormalStrength");

        uLightDirLoc         = glGetUniformLocation(worldProgram, "uLightDir");
        uLightColorLoc       = glGetUniformLocation(worldProgram, "uLightColor");
        uSkyAmbientLoc       = glGetUniformLocation(worldProgram, "uSkyAmbient");
        uGroundAmbientLoc    = glGetUniformLocation(worldProgram, "uGroundAmbient");

        uFlashPosLoc         = glGetUniformLocation(worldProgram, "uFlashPos");
        uFlashDirLoc         = glGetUniformLocation(worldProgram, "uFlashDir");
        uFlashColorLoc       = glGetUniformLocation(worldProgram, "uFlashColor");
        uFlashParamsLoc      = glGetUniformLocation(worldProgram, "uFlashParams");

        uPointPosArrayLoc    = glGetUniformLocation(worldProgram, "uPointPos");
        uPointColorArrayLoc  = glGetUniformLocation(worldProgram, "uPointColor");
        uActiveLightCountLoc = glGetUniformLocation(worldProgram, "uActiveLightCount");

        uShadowMapLoc        = glGetUniformLocation(worldProgram, "uShadowMap");
        uShadowParamsLoc     = glGetUniformLocation(worldProgram, "uShadowParams");

        uFogColorLoc         = glGetUniformLocation(worldProgram, "uFogColor");
        uFogParamsLoc        = glGetUniformLocation(worldProgram, "uFogParams");

        if (!worldMaterials.initialize(caps, config.anisotropicFilteringEnabled, resourceManager)) return false;
        if (!skybox.initialize()) return false;
        if (!shadowSystem.initialize(config)) return false;
        if (!postProcess.initialize(viewportWidth, viewportHeight, config, caps)) return false;
        if (!textRenderer.initialize()) return false;
        if (!uiRenderer.initialize()) return false;

        graphicsManager.consumeDirty();
        stateCache.invalidate();

        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);

        gles::checkError("Renderer::initialize");
        return true;
    }

    void update(float dt, bool isPaused, const FirstPersonController& player, const street21::ElectricitySystem& elec,
                bool uvEquipped = false, bool uvOn = false, bool mainFlashlightOn = true) {
        if (!isPaused) {
            elapsedTime += dt;
            if (elapsedTime > 3600.0f) elapsedTime -= 3600.0f;
        }

        uint64_t t0 = profiler.nowTicks();
        const GraphicsConfig& config = graphicsManager.getConfig();
        lighting.updateFlashlight(player.eye(), player.forward(), player.right(), player.up());
        if (uvEquipped) {
            lighting.flashlight.enabled = uvOn;
            lighting.flashlight.color = Vec3(0.48f, 0.16f, 1.00f);
            lighting.flashlight.intensity = 4.2f;
            lighting.flashlight.range = 10.5f;
            lighting.flashlight.innerCos = 0.965f;
            lighting.flashlight.outerCos = 0.875f;
            // Place the spotlight at the torch lens, just ahead of the camera.
            lighting.flashlight.position = player.eye() + player.forward() * 0.42f
                                         + player.right() * 0.16f - player.up() * 0.12f;
            lighting.flashlight.direction = player.forward().normalized();
        } else {
            lighting.flashlight.enabled = mainFlashlightOn;
            lighting.flashlight.color = Vec3(1.00f, 0.95f, 0.86f);
            lighting.flashlight.intensity = 2.75f;
            lighting.flashlight.range = 28.0f;
            lighting.flashlight.innerCos = 0.942f;
            lighting.flashlight.outerCos = 0.805f;
        }
        lighting.updateFromElectricity(elec, player.position, elapsedTime, config.maxLocalLights);
        profiler.counters().activeLights = static_cast<uint32_t>(lighting.activeLocalLightCount);
        profiler.timings().lightingSetupMs = profiler.ticksToMs(t0, profiler.nowTicks());
    }

    void beginFrame(int width, int height, float dt, bool isPaused) {
        gpuTimer.beginFrame();
        stateCache.invalidate();
        resourceManager.beginFrame();

        int validW = width > 0 ? width : 1600;
        int validH = height > 0 ? height : 720;
        bool settingsChanged = graphicsManager.consumeDirty();
        bool adaptiveChanged = adaptiveRes.update(dt, profiler.getRollingAvgFrameMs(), isPaused);

        if (validW != viewportWidth || validH != viewportHeight || settingsChanged || adaptiveChanged) {
            viewportWidth = validW;
            viewportHeight = validH;
            aspect = static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight);

            GraphicsConfig scaledCfg = graphicsManager.getConfig();
            scaledCfg.postProcessScale *= adaptiveRes.getScaleMultiplier();

            postProcess.syncSettings(viewportWidth, viewportHeight, scaledCfg, caps);
            worldMaterials.syncAnisotropy(caps, scaledCfg.anisotropicFilteringEnabled, resourceManager);
            if (scaledCfg.shadowsEnabled) {
                shadowSystem.ensureResolution(scaledCfg.shadowResolution);
            }
        }
    }

    void renderWorldPass(
        const WorldRenderData& sceneData,
        const FirstPersonController& player,
        const UVFlashlight* uvFlashlight = nullptr,
        const DOTSProjector* dotsProjector = nullptr
    ) {
        const GraphicsConfig& config = graphicsManager.getConfig();
        FrameCounters& cnt = profiler.counters();

        if (config.shadowsEnabled) {
            uint64_t tShad = profiler.nowTicks();
            shadowSystem.updateLightMatrix(player.position, lighting.lightDirection, config.shadowDistance);
            shadowSystem.beginShadowPass();
            ++cnt.fboSwitches;
            ++cnt.shaderSwitches;
            drawSceneBatches(sceneData, true, nullptr);
            shadowSystem.endShadowPass();
            ++cnt.fboSwitches;
            profiler.timings().shadowPassMs = profiler.ticksToMs(tShad, profiler.nowTicks());
        }

        uint64_t tWorld = profiler.nowTicks();
        postProcess.beginScenePass();
        ++cnt.fboSwitches;

        Mat4 projection = perspective(fovRadians, aspect, 0.05f, 200.0f);
        Vec3 camPos = player.eye();
        Mat4 view = lookAt(camPos, player.target(), Vec3(0.0f, 1.0f, 0.0f));
        viewProj = multiply(projection, view);
        FrustumPlanes frustum = FrustumPlanes::fromViewProj(viewProj);

        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        if (stateCache.useProgram(worldProgram)) ++cnt.shaderSwitches;

        glUniformMatrix4fv(uViewProjLoc, 1, GL_FALSE, viewProj.m);
        glUniformMatrix4fv(uLightViewProjLoc, 1, GL_FALSE, shadowSystem.getLightViewProj().m);
        glUniform3f(uCameraPosLoc, camPos.x, camPos.y, camPos.z);

        if (uMaterialQualityLoc >= 0) {
            glUniform3f(
                uMaterialQualityLoc,
                config.specularReflectionsEnabled ? 1.0f : 0.0f,
                config.cavityAoEnabled ? 1.0f : 0.0f,
                config.fogQuality
            );
        }

        lighting.applySceneLighting(
            uLightDirLoc, uLightColorLoc, uSkyAmbientLoc, uGroundAmbientLoc,
            uFlashPosLoc, uFlashDirLoc, uFlashColorLoc, uFlashParamsLoc,
            uPointPosArrayLoc, uPointColorArrayLoc, uActiveLightCountLoc
        );

        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, config.shadowsEnabled ? shadowSystem.getShadowTexture() : 0);
        glUniform1i(uShadowMapLoc, 3);
        ++cnt.textureSwitches;

        float pcfMode = (config.shadowPcfSamples >= 5) ? 2.0f : ((config.shadowPcfSamples >= 4) ? 1.0f : 0.0f);
        float texelSize = 1.0f / static_cast<float>(shadowSystem.getResolution());
        glUniform4f(
            uShadowParamsLoc,
            config.shadowsEnabled ? 1.0f : 0.0f,
            config.shadowBias,
            texelSize,
            pcfMode
        );

        glUniform3f(
            uFogColorLoc,
            config.atmosphere.fogColor.x,
            config.atmosphere.fogColor.y,
            config.atmosphere.fogColor.z
        );
        glUniform4f(
            uFogParamsLoc,
            config.atmosphere.fogDensity,
            config.atmosphere.fogStart,
            config.atmosphere.fogEnd,
            config.atmosphere.heightFalloff
        );

        drawSceneBatches(sceneData, false, &frustum);
        drawInstancedPrototypes(&frustum);

        // Last opaque pass: depth=1.0 lets existing geometry reject covered pixels.
        // Keep translucent UV evidence after it so the sky cannot overwrite decals.
        skybox.render(
            player.forward(),
            player.right(),
            player.up(),
            fovRadians,
            aspect,
            lighting.lightDirection,
            config.atmosphere,
            elapsedTime
        );
        ++cnt.shaderSwitches;
        ++cnt.drawCalls;
        cnt.triangles += 2;

        if (uvFlashlight && uvFlashlight->isOn()) {
            uvFlashlight->renderWorldEvidence(viewProj, player);
            ++cnt.shaderSwitches;
            cnt.drawCalls += 3;
            cnt.triangles += 6;
        }
        if (dotsProjector && dotsProjector->isDeployed()) {
            dotsProjector->renderWorld(viewProj, player, lighting);
            ++cnt.shaderSwitches;
            cnt.drawCalls += dotsProjector->isOn() ? 3 : 1;
            cnt.triangles += 260;
        }

        profiler.timings().worldPassMs = profiler.ticksToMs(tWorld, profiler.nowTicks());

        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);

        uint64_t tPost = profiler.nowTicks();
        postProcess.endSceneAndCompositeToBackbuffer(viewportWidth, viewportHeight, config, elapsedTime);
        ++cnt.fboSwitches;
        ++cnt.shaderSwitches;
        ++cnt.drawCalls;
        cnt.triangles += 2;
        profiler.timings().postProcessMs = profiler.ticksToMs(tPost, profiler.nowTicks());
    }

    void renderPlayerGadgets(
        const FirstPersonController& player,
        const Interaction& interaction,
        EMFReader& emf,
        IRThermometer& irTherm,
        UVFlashlight& uvFlashlight,
        DOTSProjector& dotsProjector
    ) {
        if (interaction.isEMFEquipped()) {
            emf.render(player, viewProj, lighting, aspect);
            profiler.counters().drawCalls += 8;
        } else if (interaction.isIRThermometerEquipped()) {
            irTherm.render(player, viewProj, lighting, aspect);
            profiler.counters().drawCalls += 7;
        } else if (interaction.isUVFlashlightEquipped()) {
            uvFlashlight.render(player, viewProj, lighting, aspect);
            profiler.counters().drawCalls += 1;
        } else if (interaction.isDOTSProjectorEquipped()) {
            dotsProjector.renderHandheld(player, viewProj, lighting, aspect);
            profiler.counters().drawCalls += 1;
        }
    }

    void renderFrontEnd(int screen, int width, int height) {
        uiRenderer.setViewportForFrontEnd(static_cast<float>(width), static_cast<float>(height));
        uiRenderer.renderFrontEnd(screen, graphicsManager.getActivePreset(), textRenderer);
    }

    void renderUI(
        const TouchInput& touch,
        const Interaction& interaction,
        const EMFReader& emf,
        const IRThermometer& irTherm,
        const UVFlashlight& uvFlashlight,
        const street21::InteractionTarget& worldTarget,
        const PauseSystem& pauseSystem,
        const paranormal::GhostManager* ghostManager = nullptr,
        const paranormal::JournalUI* journal = nullptr,
        const paranormal::InvestigationManager* investigation = nullptr,
        const DOTSProjector* dotsProjector = nullptr,
        bool mainFlashlightOn = true
    ) {
        uint64_t tUi = profiler.nowTicks();
        uiRenderer.render(
            touch,
            interaction,
            emf,
            irTherm,
            uvFlashlight,
            worldTarget,
            pauseSystem,
            graphicsManager.getActivePreset(),
            viewProj,
            textRenderer,
            ghostManager,
            journal,
            investigation,
            dotsProjector != nullptr && interaction.isDOTSProjectorEquipped(),
            dotsProjector != nullptr && dotsProjector->isDeployed(),
            dotsProjector != nullptr && dotsProjector->isOn(),
            dotsProjector != nullptr && dotsProjector->hasObservedManifestation(),
            mainFlashlightOn
        );
        renderPerformanceOverlay();
#ifndef NDEBUG
        if (showTextDiagnosticOverlay) {
            const float w = static_cast<float>(viewportWidth > 0 ? viewportWidth : 1600);
            const float h = static_cast<float>(viewportHeight > 0 ? viewportHeight : 720);
            textRenderer.renderDiagnosticTestOverlay(w, h);
        }
#endif
        resourceManager.recordBufferUpload(textRenderer.getLastFrameUploadBytes());
        profiler.counters().drawCalls += 3;
        profiler.timings().uiPassMs = profiler.ticksToMs(tUi, profiler.nowTicks());
    }

    void endFrame() {
        gpuTimer.endFrame();
        profiler.endFrame(gpuTimer.getLastGpuMs());
    }

    void shutdown() {
        gpuTimer.shutdown();
        uiRenderer.shutdown();
        textRenderer.shutdown();
        postProcess.shutdown();
        shadowSystem.shutdown();
        skybox.shutdown();
        worldMaterials.shutdown();
        resourceManager.shutdown();
        worldProgram = 0;
    }
};

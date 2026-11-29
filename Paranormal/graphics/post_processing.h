#pragma once
#include <GLES3/gl3.h>
#include <algorithm>
#include "openGLES.h"
#include "graphics_config.h"
#include "anti_aliasing.h"
#include "bloom.h"
#include "color_grading.h"

class PostProcessingPipeline {
private:
    GLuint quadVao = 0;
    GLuint quadVbo = 0;

    GLuint msaaFbo = 0;
    GLuint msaaColorRbo = 0;
    GLuint msaaDepthRbo = 0;

    GLuint sceneFbo = 0;
    GLuint sceneColorTex = 0;
    GLuint sceneDepthRbo = 0;

    GLuint gradedFbo = 0;
    GLuint gradedColorTex = 0;

    int rtWidth = 0;
    int rtHeight = 0;
    int allocatedSamples = -1;
    bool usingHalfFloat = false;
    bool supportsMsaaRenderToTexture = false;
    bool usingMsaaRenderToTexture = false;
    bool gradedTargetAllocated = false;

    AntiAliasingSystem aaSystem;
    BloomSystem bloomSystem;
    ColorGradingPass colorGrading;

    void destroyRenderTargets() {
        gles::deleteFramebuffer(msaaFbo);
        gles::deleteRenderbuffer(msaaColorRbo);
        gles::deleteRenderbuffer(msaaDepthRbo);

        gles::deleteFramebuffer(sceneFbo);
        gles::deleteTexture(sceneColorTex);
        gles::deleteRenderbuffer(sceneDepthRbo);

        gles::deleteFramebuffer(gradedFbo);
        gles::deleteTexture(gradedColorTex);

        rtWidth = 0;
        rtHeight = 0;
        allocatedSamples = -1;
        gradedTargetAllocated = false;
        usingMsaaRenderToTexture = false;
    }

    bool allocateGradedTarget(int w, int h) {
        gles::deleteFramebuffer(gradedFbo);
        gles::deleteTexture(gradedColorTex);
        gradedTargetAllocated = false;

        glGenTextures(1, &gradedColorTex);
        glBindTexture(GL_TEXTURE_2D, gradedColorTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

        glGenFramebuffers(1, &gradedFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, gradedFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gradedColorTex, 0);
        if (!gles::validateFramebuffer(GL_FRAMEBUFFER, "GradedLDRFBO")) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glBindTexture(GL_TEXTURE_2D, 0);
            return false;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
        gradedTargetAllocated = true;
        return true;
    }

    bool allocateRenderTargets(int width, int height, int msaaSamples, bool halfFloat, bool needFxaaTarget) {
        destroyRenderTargets();

        rtWidth = std::max(64, width);
        rtHeight = std::max(64, height);
        allocatedSamples = msaaSamples;
        usingHalfFloat = halfFloat;

        GLenum colorInternal = halfFloat ? GL_RGBA16F : GL_RGBA8;
        GLenum colorType = halfFloat ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;

        // 1. Single-sample scene resolve target
        glGenTextures(1, &sceneColorTex);
        glBindTexture(GL_TEXTURE_2D, sceneColorTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, colorInternal, rtWidth, rtHeight, 0, GL_RGBA, colorType, nullptr);

        glGenFramebuffers(1, &sceneFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneColorTex, 0);

        if (msaaSamples <= 1) {
            glGenRenderbuffers(1, &sceneDepthRbo);
            glBindRenderbuffer(GL_RENDERBUFFER, sceneDepthRbo);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, rtWidth, rtHeight);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, sceneDepthRbo);
        }

        if (!gles::validateFramebuffer(GL_FRAMEBUFFER, "SceneResolveFBO")) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return false;
        }

        // 2. Multisample FBO. Prefer EXT_multisampled_render_to_texture on
        // tile-based GPUs; retain the conventional renderbuffer+blit path.
        if (msaaSamples > 1) {
            glGenFramebuffers(1, &msaaFbo);
            glBindFramebuffer(GL_FRAMEBUFFER, msaaFbo);

            bool msaaFboValid = false;
            if (supportsMsaaRenderToTexture &&
                gles::pglFramebufferTexture2DMultisampleEXT &&
                gles::pglRenderbufferStorageMultisampleEXT) {
                gles::pglFramebufferTexture2DMultisampleEXT(
                    GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                    sceneColorTex, 0, msaaSamples);
                glGenRenderbuffers(1, &msaaDepthRbo);
                glBindRenderbuffer(GL_RENDERBUFFER, msaaDepthRbo);
                gles::pglRenderbufferStorageMultisampleEXT(
                    GL_RENDERBUFFER, msaaSamples, GL_DEPTH_COMPONENT24, rtWidth, rtHeight);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msaaDepthRbo);
                GLint actualSamples = 0;
                glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &actualSamples);
                if (actualSamples > 0 && actualSamples != msaaSamples) {
                    SDL_Log("PostProcessing: requested %dx MSAA, driver allocated %dx (render-to-texture).",
                            msaaSamples, actualSamples);
                    aaSystem.notifyActualMsaaSamples(actualSamples);
                    allocatedSamples = actualSamples;
                }
                msaaFboValid = gles::validateFramebuffer(GL_FRAMEBUFFER, "SceneMSAARTTFBO");
                if (msaaFboValid) {
                    usingMsaaRenderToTexture = true;
                    SDL_Log("PostProcessing: using EXT_multisampled_render_to_texture (%dx).", msaaSamples);
                } else {
                    SDL_Log("PostProcessing: MSAA render-to-texture FBO rejected; trying blit fallback.");
                    gles::deleteRenderbuffer(msaaDepthRbo);
                    glBindFramebuffer(GL_FRAMEBUFFER, msaaFbo);
                }
            }

            if (!msaaFboValid) {
                glGenRenderbuffers(1, &msaaColorRbo);
                glBindRenderbuffer(GL_RENDERBUFFER, msaaColorRbo);
                glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaaSamples, colorInternal, rtWidth, rtHeight);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msaaColorRbo);

                glGenRenderbuffers(1, &msaaDepthRbo);
                glBindRenderbuffer(GL_RENDERBUFFER, msaaDepthRbo);
                glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaaSamples, GL_DEPTH_COMPONENT24, rtWidth, rtHeight);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msaaDepthRbo);
                GLint actualSamples = 0;
                glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &actualSamples);
                if (actualSamples > 0 && actualSamples != msaaSamples) {
                    SDL_Log("PostProcessing: requested %dx MSAA, driver allocated %dx (blit fallback).",
                            msaaSamples, actualSamples);
                    aaSystem.notifyActualMsaaSamples(actualSamples);
                    allocatedSamples = actualSamples;
                }

                msaaFboValid = gles::validateFramebuffer(GL_FRAMEBUFFER, "SceneMSAAFBO");
            }

            if (!msaaFboValid) {
                SDL_Log("PostProcessing: MSAA FBO unsupported for %dx samples, falling back to single-sample + FXAA.", msaaSamples);
                gles::deleteFramebuffer(msaaFbo);
                gles::deleteRenderbuffer(msaaColorRbo);
                gles::deleteRenderbuffer(msaaDepthRbo);
                allocatedSamples = 0;
                usingMsaaRenderToTexture = false;
                aaSystem.notifyMsaaFboFallbackToFxaa();
                needFxaaTarget = true;

                glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
                glGenRenderbuffers(1, &sceneDepthRbo);
                glBindRenderbuffer(GL_RENDERBUFFER, sceneDepthRbo);
                glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, rtWidth, rtHeight);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, sceneDepthRbo);
                if (!gles::validateFramebuffer(GL_FRAMEBUFFER, "SceneFallbackFBO")) {
                    glBindFramebuffer(GL_FRAMEBUFFER, 0);
                    return false;
                }
            }
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        // 3. Allocate FXAA intermediate FBO ONLY when FXAA is active
        if (needFxaaTarget) {
            if (!allocateGradedTarget(rtWidth, rtHeight)) {
                return false;
            }
        }

        return true;
    }

public:
    bool initialize(int windowWidth, int windowHeight, const GraphicsConfig& config, const gles::Capabilities& caps) {
        const GLfloat quadData[] = {
            -1.0f, -1.0f,  0.0f, 0.0f,
             1.0f, -1.0f,  1.0f, 0.0f,
            -1.0f,  1.0f,  0.0f, 1.0f,
             1.0f,  1.0f,  1.0f, 1.0f
        };

        quadVao = gles::createVertexArray();
        quadVbo = gles::createBuffer(GL_ARRAY_BUFFER, sizeof(quadData), quadData, GL_STATIC_DRAW);
        if (!quadVao || !quadVbo) return false;

        glBindVertexArray(quadVao);
        glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<const void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<const void*>(2 * sizeof(float)));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        if (!aaSystem.initialize(config, caps)) return false;

        int scaledW = std::max(64, static_cast<int>(windowWidth * config.postProcessScale));
        int scaledH = std::max(64, static_cast<int>(windowHeight * config.postProcessScale));
        bool halfFloat = caps.colorBufferHalfFloatSupported;
        supportsMsaaRenderToTexture = caps.multisampledRenderToTextureSupported;

        if (!allocateRenderTargets(scaledW, scaledH, aaSystem.getActiveMsaaSamples(), halfFloat, aaSystem.isFXAAActive())) {
            return false;
        }

        if (!bloomSystem.initialize(scaledW, scaledH, config, halfFloat)) return false;
        if (!colorGrading.initialize()) return false;

        return true;
    }

    bool syncSettings(int windowWidth, int windowHeight, const GraphicsConfig& config, const gles::Capabilities& caps) {
        aaSystem.applyMode(config.aaMode, caps);
        int scaledW = std::max(64, static_cast<int>(windowWidth * config.postProcessScale));
        int scaledH = std::max(64, static_cast<int>(windowHeight * config.postProcessScale));
        int desiredSamples = aaSystem.getActiveMsaaSamples();
        bool needFxaa = aaSystem.isFXAAActive();

        if (scaledW != rtWidth || scaledH != rtHeight || desiredSamples != allocatedSamples) {
            if (!allocateRenderTargets(scaledW, scaledH, desiredSamples, usingHalfFloat, needFxaa)) {
                return false;
            }
        } else if (needFxaa && !gradedTargetAllocated) {
            if (!allocateGradedTarget(rtWidth, rtHeight)) {
                return false;
            }
        }

        if (config.bloomEnabled) {
            return bloomSystem.resize(scaledW, scaledH, config.bloomMipDivisor, usingHalfFloat);
        }
        return true;
    }

    void beginScenePass() const {
        GLuint targetFbo = (msaaFbo != 0) ? msaaFbo : sceneFbo;
        glBindFramebuffer(GL_FRAMEBUFFER, targetFbo);
        glViewport(0, 0, rtWidth, rtHeight);
        glClearColor(0.035f, 0.052f, 0.078f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void endSceneAndCompositeToBackbuffer(
        int backbufferWidth,
        int backbufferHeight,
        const GraphicsConfig& config,
        float timeSeconds
    ) {
        // 1. Resolve MSAA renderbuffer into single-sample sceneColorTex & invalidate tile MSAA buffers
        if (msaaFbo != 0 && usingMsaaRenderToTexture) {
            // The extension resolves the multisampled texture when the FBO is
            // no longer bound. Preserve color; discard only transient depth.
            glBindFramebuffer(GL_FRAMEBUFFER, msaaFbo);
            const GLenum depthAtt = GL_DEPTH_ATTACHMENT;
            glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &depthAtt);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        } else if (msaaFbo != 0) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, msaaFbo);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, sceneFbo);
            glBlitFramebuffer(
                0, 0, rtWidth, rtHeight,
                0, 0, rtWidth, rtHeight,
                GL_COLOR_BUFFER_BIT,
                GL_NEAREST
            );

            const GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_DEPTH_ATTACHMENT};
            glInvalidateFramebuffer(GL_READ_FRAMEBUFFER, 2, attachments);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        } else {
            // Discard single-sample depth buffer once world geometry pass is complete
            glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
            const GLenum depthAtt = GL_DEPTH_ATTACHMENT;
            glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &depthAtt);
        }

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);

        // 2. Bloom extraction + separable Gaussian blur (only when enabled)
        GLuint bloomTex = 0;
        if (config.bloomEnabled && config.bloomIntensity > 0.001f) {
            bloomTex = bloomSystem.execute(sceneColorTex, config.bloomThreshold, quadVao);
        }

        // 3. Tone mapping + Color grading + Vignette (+ FXAA ONLY if active and MSAA is off)
        if (aaSystem.isFXAAActive() && gradedFbo != 0) {
            glBindFramebuffer(GL_FRAMEBUFFER, gradedFbo);
            glViewport(0, 0, rtWidth, rtHeight);
            colorGrading.render(sceneColorTex, bloomTex, config, timeSeconds, quadVao);

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, backbufferWidth, backbufferHeight);
            aaSystem.renderFXAA(gradedColorTex, rtWidth, rtHeight, quadVao);
        } else {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, backbufferWidth, backbufferHeight);
            colorGrading.render(sceneColorTex, bloomTex, config, timeSeconds, quadVao);
        }

        glEnable(GL_DEPTH_TEST);
    }

    int getInternalWidth() const { return rtWidth; }
    int getInternalHeight() const { return rtHeight; }
    const AntiAliasingSystem& getAA() const { return aaSystem; }

    void shutdown() {
        colorGrading.shutdown();
        bloomSystem.shutdown();
        aaSystem.shutdown();
        destroyRenderTargets();
        gles::deleteVertexArray(quadVao);
        gles::deleteBuffer(quadVbo);
    }
};

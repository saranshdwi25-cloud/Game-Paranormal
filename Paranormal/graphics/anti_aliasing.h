#pragma once
#include <SDL2/SDL.h>
#include <GLES3/gl3.h>
#include "openGLES.h"
#include "graphics_config.h"

class AntiAliasingSystem {
private:
    GLuint fxaaProgram = 0;
    GLint uTexLoc = -1;
    GLint uTexelSizeLoc = -1;

    AntiAliasingMode activeMode = AntiAliasingMode::None;
    int activeMsaaSamples = 0;
    int sdlWindowSamples = 0;

public:
    static void configureSDLAttributes(AntiAliasingMode desiredMode) {
        int requestedSamples = 0;
        if (desiredMode == AntiAliasingMode::MSAA4x) {
            requestedSamples = 4;
        } else if (desiredMode == AntiAliasingMode::MSAA2x) {
            requestedSamples = 2;
        }

        if (requestedSamples > 0) {
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, requestedSamples);
        } else {
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
        }
    }

    static int verifySDLMultisample() {
        int buffers = 0;
        int samples = 0;
        SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buffers);
        SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &samples);
        return (buffers > 0 && samples > 1) ? samples : 0;
    }

    bool initialize(const GraphicsConfig& config, const gles::Capabilities& caps) {
        sdlWindowSamples = verifySDLMultisample();

        const char* fxaaVS =
            "#version 300 es\n"
            "layout(location = 0) in vec2 aPosition;\n"
            "layout(location = 1) in vec2 aTexCoord;\n"
            "out vec2 vUv;\n"
            "void main() {\n"
            "    vUv = aTexCoord;\n"
            "    gl_Position = vec4(aPosition, 0.0, 1.0);\n"
            "}\n";

        const char* fxaaFS =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec2 vUv;\n"
            "uniform sampler2D uTexture;\n"
            "uniform vec2 uTexelSize;\n"
            "out vec4 fragColor;\n"
            "float luma(vec3 c) {\n"
            "    return dot(c, vec3(0.299, 0.587, 0.114));\n"
            "}\n"
            "void main() {\n"
            "    vec3 rgbM  = texture(uTexture, vUv).rgb;\n"
            "    vec3 rgbNW = texture(uTexture, vUv + vec2(-1.0, -1.0) * uTexelSize).rgb;\n"
            "    vec3 rgbNE = texture(uTexture, vUv + vec2( 1.0, -1.0) * uTexelSize).rgb;\n"
            "    vec3 rgbSW = texture(uTexture, vUv + vec2(-1.0,  1.0) * uTexelSize).rgb;\n"
            "    vec3 rgbSE = texture(uTexture, vUv + vec2( 1.0,  1.0) * uTexelSize).rgb;\n"
            "    float lumaM  = luma(rgbM);\n"
            "    float lumaNW = luma(rgbNW);\n"
            "    float lumaNE = luma(rgbNE);\n"
            "    float lumaSW = luma(rgbSW);\n"
            "    float lumaSE = luma(rgbSE);\n"
            "    float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));\n"
            "    float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));\n"
            "    float lumaRange = lumaMax - lumaMin;\n"
            "    if (lumaRange < max(0.04, lumaMax * 0.125)) {\n"
            "        fragColor = vec4(rgbM, 1.0);\n"
            "        return;\n"
            "    }\n"
            "    vec2 dir;\n"
            "    dir.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE));\n"
            "    dir.y =  ((lumaNW + lumaSW) - (lumaNE + lumaSE));\n"
            "    float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * 0.03125, 0.0078125);\n"
            "    float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);\n"
            "    dir = clamp(dir * rcpDirMin, vec2(-6.0), vec2(6.0)) * uTexelSize;\n"
            "    vec3 rgbA = 0.5 * (\n"
            "        texture(uTexture, vUv + dir * (1.0 / 3.0 - 0.5)).rgb +\n"
            "        texture(uTexture, vUv + dir * (2.0 / 3.0 - 0.5)).rgb\n"
            "    );\n"
            "    vec3 rgbB = rgbA * 0.5 + 0.25 * (\n"
            "        texture(uTexture, vUv + dir * -0.5).rgb +\n"
            "        texture(uTexture, vUv + dir *  0.5).rgb\n"
            "    );\n"
            "    float lumaB = luma(rgbB);\n"
            "    if (lumaB < lumaMin || lumaB > lumaMax) {\n"
            "        fragColor = vec4(rgbA, 1.0);\n"
            "    } else {\n"
            "        fragColor = vec4(rgbB, 1.0);\n"
            "    }\n"
            "}\n";

        fxaaProgram = gles::createProgram(fxaaVS, fxaaFS, nullptr, 0, "FXAA_ES3");
        if (!fxaaProgram) return false;

        uTexLoc = glGetUniformLocation(fxaaProgram, "uTexture");
        uTexelSizeLoc = glGetUniformLocation(fxaaProgram, "uTexelSize");

        applyMode(config.aaMode, caps);
        return true;
    }

    void applyMode(AntiAliasingMode requestedMode, const gles::Capabilities& caps) {
        activeMsaaSamples = 0;
        activeMode = requestedMode;

        if (requestedMode == AntiAliasingMode::MSAA4x) {
            if (caps.maxSamples >= 4) {
                activeMsaaSamples = 4;
                activeMode = AntiAliasingMode::MSAA4x;
            } else if (caps.maxSamples >= 2) {
                activeMsaaSamples = 2;
                activeMode = AntiAliasingMode::MSAA2x;
            } else {
                activeMode = AntiAliasingMode::FXAA;
            }
        } else if (requestedMode == AntiAliasingMode::MSAA2x) {
            if (caps.maxSamples >= 2) {
                activeMsaaSamples = 2;
                activeMode = AntiAliasingMode::MSAA2x;
            } else {
                activeMode = AntiAliasingMode::FXAA;
            }
        }
    }

    void notifyMsaaFboFallbackToFxaa() {
        activeMsaaSamples = 0;
        activeMode = AntiAliasingMode::FXAA;
    }

    void notifyActualMsaaSamples(int actualSamples) {
        if (actualSamples <= 1) {
            activeMsaaSamples = 0;
            activeMode = AntiAliasingMode::FXAA;
        } else {
            activeMsaaSamples = actualSamples;
            activeMode = (actualSamples >= 4) ? AntiAliasingMode::MSAA4x : AntiAliasingMode::MSAA2x;
        }
    }

    AntiAliasingMode getActiveMode() const { return activeMode; }
    int getActiveMsaaSamples() const { return activeMsaaSamples; }
    bool isFXAAActive() const { return activeMode == AntiAliasingMode::FXAA && activeMsaaSamples == 0; }

    const char* getActiveModeName() const {
        switch (activeMode) {
            case AntiAliasingMode::None:   return "OFF";
            case AntiAliasingMode::FXAA:   return "FXAA";
            case AntiAliasingMode::MSAA2x: return "MSAA 2X";
            case AntiAliasingMode::MSAA4x: return "MSAA 4X";
            default:                       return "OFF";
        }
    }

    void renderFXAA(GLuint sourceTexture, int width, int height, GLuint fullscreenQuadVao) const {
        if (!fxaaProgram || !sourceTexture || !fullscreenQuadVao) return;

        glUseProgram(fxaaProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sourceTexture);
        glUniform1i(uTexLoc, 0);
        glUniform2f(
            uTexelSizeLoc,
            width > 0 ? (1.0f / static_cast<float>(width)) : (1.0f / 1600.0f),
            height > 0 ? (1.0f / static_cast<float>(height)) : (1.0f / 720.0f)
        );

        glBindVertexArray(fullscreenQuadVao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);
    }

    void shutdown() {
        gles::deleteProgram(fxaaProgram);
    }
};

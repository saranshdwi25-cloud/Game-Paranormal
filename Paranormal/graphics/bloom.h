#pragma once
#include <GLES3/gl3.h>
#include <algorithm>
#include "openGLES.h"
#include "graphics_config.h"

class BloomSystem {
private:
    GLuint extractProgram = 0;
    GLuint blurProgram = 0;

    GLuint fboA = 0;
    GLuint fboB = 0;
    GLuint texA = 0;
    GLuint texB = 0;

    int bloomW = 0;
    int bloomH = 0;
    int divisor = 4;

    GLint uExtractTexLoc = -1;
    GLint uThresholdLoc = -1;

    GLint uBlurTexLoc = -1;
    GLint uBlurDirectionLoc = -1;

    void destroyTargets() {
        gles::deleteFramebuffer(fboA);
        gles::deleteFramebuffer(fboB);
        gles::deleteTexture(texA);
        gles::deleteTexture(texB);
        bloomW = 0;
        bloomH = 0;
    }

    bool allocateTargets(int width, int height, bool useHalfFloat) {
        destroyTargets();

        bloomW = std::max(64, width / divisor);
        bloomH = std::max(64, height / divisor);

        GLenum internalFmt = useHalfFloat ? GL_RGBA16F : GL_RGBA8;
        GLenum pixelType = useHalfFloat ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;

        auto makeTarget = [&](GLuint& outFbo, GLuint& outTex, const char* label) -> bool {
            glGenTextures(1, &outTex);
            glBindTexture(GL_TEXTURE_2D, outTex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, internalFmt, bloomW, bloomH, 0, GL_RGBA, pixelType, nullptr);

            glGenFramebuffers(1, &outFbo);
            glBindFramebuffer(GL_FRAMEBUFFER, outFbo);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, outTex, 0);

            bool ok = gles::validateFramebuffer(GL_FRAMEBUFFER, label);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glBindTexture(GL_TEXTURE_2D, 0);
            return ok;
        };

        if (!makeTarget(fboA, texA, "BloomFBO_A")) return false;
        if (!makeTarget(fboB, texB, "BloomFBO_B")) return false;
        return true;
    }

public:
    bool initialize(int sceneWidth, int sceneHeight, const GraphicsConfig& config, bool useHalfFloat) {
        divisor = std::max(2, config.bloomMipDivisor);

        const char* quadVS =
            "#version 300 es\n"
            "layout(location = 0) in vec2 aPosition;\n"
            "layout(location = 1) in vec2 aTexCoord;\n"
            "out vec2 vUv;\n"
            "void main() {\n"
            "    vUv = aTexCoord;\n"
            "    gl_Position = vec4(aPosition, 0.0, 1.0);\n"
            "}\n";

        const char* extractFS =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec2 vUv;\n"
            "uniform sampler2D uSceneTex;\n"
            "uniform float uThreshold;\n"
            "out vec4 fragColor;\n"
            "void main() {\n"
            "    vec3 c = texture(uSceneTex, vUv).rgb;\n"
            "    float brightness = max(c.r, max(c.g, c.b));\n"
            "    float knee = 0.25;\n"
            "    float soft = clamp(brightness - uThreshold + knee, 0.0, 2.0 * knee);\n"
            "    soft = (soft * soft) / (4.0 * knee + 0.0001);\n"
            "    float contribution = clamp(max(soft, brightness - uThreshold) / max(brightness, 0.0001), 0.0, 1.0);\n"
            "    fragColor = vec4(c * contribution, 1.0);\n"
            "}\n";

        // 5-tap hardware-bilinear separable Gaussian (equivalent to 9-tap discrete kernel)
        const char* blurFS =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec2 vUv;\n"
            "uniform sampler2D uSourceTex;\n"
            "uniform vec2 uDirection;\n"
            "out vec4 fragColor;\n"
            "void main() {\n"
            "    vec2 off1 = uDirection * 1.384615;\n"
            "    vec2 off2 = uDirection * 3.230769;\n"
            "    vec3 result = texture(uSourceTex, vUv).rgb * 0.227027;\n"
            "    result += (texture(uSourceTex, vUv + off1).rgb + texture(uSourceTex, vUv - off1).rgb) * 0.316216;\n"
            "    result += (texture(uSourceTex, vUv + off2).rgb + texture(uSourceTex, vUv - off2).rgb) * 0.070270;\n"
            "    fragColor = vec4(result, 1.0);\n"
            "}\n";

        extractProgram = gles::createProgram(quadVS, extractFS, nullptr, 0, "BloomExtract_ES3");
        if (!extractProgram) return false;

        blurProgram = gles::createProgram(quadVS, blurFS, nullptr, 0, "BloomBlur_ES3");
        if (!blurProgram) return false;

        uExtractTexLoc = glGetUniformLocation(extractProgram, "uSceneTex");
        uThresholdLoc  = glGetUniformLocation(extractProgram, "uThreshold");

        uBlurTexLoc       = glGetUniformLocation(blurProgram, "uSourceTex");
        uBlurDirectionLoc = glGetUniformLocation(blurProgram, "uDirection");

        return allocateTargets(sceneWidth, sceneHeight, useHalfFloat);
    }

    bool resize(int sceneWidth, int sceneHeight, int newDivisor, bool useHalfFloat) {
        int targetDiv = std::max(2, newDivisor);
        int targetW = std::max(64, sceneWidth / targetDiv);
        int targetH = std::max(64, sceneHeight / targetDiv);
        if (targetW == bloomW && targetH == bloomH && targetDiv == divisor && fboA != 0) {
            return true;
        }
        divisor = targetDiv;
        return allocateTargets(sceneWidth, sceneHeight, useHalfFloat);
    }

    GLuint execute(GLuint sceneTexture, float threshold, GLuint fullscreenQuadVao) {
        if (!extractProgram || !blurProgram || !fboA || !fboB || !fullscreenQuadVao) {
            return 0;
        }

        glViewport(0, 0, bloomW, bloomH);
        glBindVertexArray(fullscreenQuadVao);
        glActiveTexture(GL_TEXTURE0);

        // Pass 1: Bright-pass extraction into fboA
        glBindFramebuffer(GL_FRAMEBUFFER, fboA);
        glUseProgram(extractProgram);
        glBindTexture(GL_TEXTURE_2D, sceneTexture);
        glUniform1i(uExtractTexLoc, 0);
        glUniform1f(uThresholdLoc, threshold);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        // Pass 2: Horizontal Gaussian blur (texA -> fboB)
        glBindFramebuffer(GL_FRAMEBUFFER, fboB);
        glUseProgram(blurProgram);
        glBindTexture(GL_TEXTURE_2D, texA);
        glUniform1i(uBlurTexLoc, 0);
        glUniform2f(uBlurDirectionLoc, 1.0f / static_cast<float>(bloomW), 0.0f);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        // Pass 3: Vertical Gaussian blur (texB -> fboA)
        glBindFramebuffer(GL_FRAMEBUFFER, fboA);
        glBindTexture(GL_TEXTURE_2D, texB);
        glUniform2f(uBlurDirectionLoc, 0.0f, 1.0f / static_cast<float>(bloomH));
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        glBindVertexArray(0);
        return texA;
    }

    void shutdown() {
        destroyTargets();
        gles::deleteProgram(extractProgram);
        gles::deleteProgram(blurProgram);
    }
};

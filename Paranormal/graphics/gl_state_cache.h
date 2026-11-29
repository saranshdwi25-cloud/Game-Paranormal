#pragma once
#include <GLES3/gl3.h>
#include <cstdint>

class GLStateCache {
private:
    GLuint boundProgram = 0xFFFFFFFFu;
    GLuint boundVao = 0xFFFFFFFFu;
    GLuint boundFbo = 0xFFFFFFFFu;
    GLuint activeTexUnit = 0xFFFFFFFFu;
    GLuint boundTextures[8];

    int depthTestState = -1;
    int depthMaskState = -1;
    int blendState = -1;
    GLenum blendSrc = GL_ZERO;
    GLenum blendDst = GL_ZERO;
    int cullFaceState = -1;
    GLenum cullMode = GL_BACK;

public:
    GLStateCache() {
        invalidate();
    }

    void invalidate() {
        boundProgram = 0xFFFFFFFFu;
        boundVao = 0xFFFFFFFFu;
        boundFbo = 0xFFFFFFFFu;
        activeTexUnit = 0xFFFFFFFFu;
        for (int i = 0; i < 8; ++i) {
            boundTextures[i] = 0xFFFFFFFFu;
        }
        depthTestState = -1;
        depthMaskState = -1;
        blendState = -1;
        blendSrc = GL_ZERO;
        blendDst = GL_ZERO;
        cullFaceState = -1;
        cullMode = GL_BACK;
    }

    bool useProgram(GLuint program) {
        if (boundProgram == program) return false;
        boundProgram = program;
        glUseProgram(program);
        return true;
    }

    bool bindVertexArray(GLuint vao) {
        if (boundVao == vao) return false;
        boundVao = vao;
        glBindVertexArray(vao);
        return true;
    }

    bool bindFramebuffer(GLuint fbo) {
        if (boundFbo == fbo) return false;
        boundFbo = fbo;
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        return true;
    }

    bool bindTexture2D(int unit, GLuint tex) {
        if (unit < 0 || unit >= 8) return false;
        if (boundTextures[unit] == tex) return false;
        if (activeTexUnit != static_cast<GLuint>(unit)) {
            activeTexUnit = static_cast<GLuint>(unit);
            glActiveTexture(GL_TEXTURE0 + unit);
        }
        boundTextures[unit] = tex;
        glBindTexture(GL_TEXTURE_2D, tex);
        return true;
    }

    void setDepthTest(bool enabled) {
        int v = enabled ? 1 : 0;
        if (depthTestState == v) return;
        depthTestState = v;
        if (enabled) glEnable(GL_DEPTH_TEST);
        else glDisable(GL_DEPTH_TEST);
    }

    void setDepthMask(bool writeEnabled) {
        int v = writeEnabled ? 1 : 0;
        if (depthMaskState == v) return;
        depthMaskState = v;
        glDepthMask(writeEnabled ? GL_TRUE : GL_FALSE);
    }

    void setBlend(bool enabled, GLenum src = GL_SRC_ALPHA, GLenum dst = GL_ONE_MINUS_SRC_ALPHA) {
        int v = enabled ? 1 : 0;
        if (blendState != v) {
            blendState = v;
            if (enabled) glEnable(GL_BLEND);
            else glDisable(GL_BLEND);
        }
        if (enabled && (blendSrc != src || blendDst != dst)) {
            blendSrc = src;
            blendDst = dst;
            glBlendFunc(src, dst);
        }
    }

    void setCullFace(bool enabled, GLenum mode = GL_BACK) {
        int v = enabled ? 1 : 0;
        if (cullFaceState != v) {
            cullFaceState = v;
            if (enabled) glEnable(GL_CULL_FACE);
            else glDisable(GL_CULL_FACE);
        }
        if (enabled && cullMode != mode) {
            cullMode = mode;
            glCullFace(mode);
        }
    }
};

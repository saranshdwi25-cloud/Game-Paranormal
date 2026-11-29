#pragma once
#include <GLES3/gl3.h>
#include <cmath>
#include "openGLES.h"
#include "math3d.h"
#include "graphics_config.h"

class ShadowSystem {
private:
    GLuint depthProgram = 0;
    GLuint shadowFbo = 0;
    GLuint shadowDepthTex = 0;

    GLint uLightMvpLoc = -1;

    int resolution = 1024;
    Mat4 lightViewProj = Mat4::identity();
    Vec3 activeSnappedFocus = Vec3(0.0f, 0.0f, 0.0f);
    float activeOrthoHalf = 22.0f;
    bool initialized = false;

    static Mat4 orthographic(float left, float right, float bottom, float top, float nearZ, float farZ) {
        Mat4 r = {};
        r.m[0]  = 2.0f / (right - left);
        r.m[5]  = 2.0f / (top - bottom);
        r.m[10] = -2.0f / (farZ - nearZ);
        r.m[12] = -(right + left) / (right - left);
        r.m[13] = -(top + bottom) / (top - bottom);
        r.m[14] = -(farZ + nearZ) / (farZ - nearZ);
        r.m[15] = 1.0f;
        return r;
    }

    void destroyTargets() {
        gles::deleteFramebuffer(shadowFbo);
        gles::deleteTexture(shadowDepthTex);
    }

    bool allocateTargets(int res) {
        destroyTargets();
        resolution = res;

        glGenTextures(1, &shadowDepthTex);
        glBindTexture(GL_TEXTURE_2D, shadowDepthTex);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_DEPTH_COMPONENT24,
            resolution,
            resolution,
            0,
            GL_DEPTH_COMPONENT,
            GL_UNSIGNED_INT,
            nullptr
        );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

        glGenFramebuffers(1, &shadowFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowDepthTex, 0);

        const GLenum noneDraw = GL_NONE;
        glDrawBuffers(1, &noneDraw);
        glReadBuffer(GL_NONE);

        bool ok = gles::validateFramebuffer(GL_FRAMEBUFFER, "ShadowDepthFBO");
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
        return ok;
    }

public:
    bool initialize(const GraphicsConfig& config) {
        const char* vs =
            "#version 300 es\n"
            "layout(location = 0) in vec3 aPosition;\n"
            "uniform mat4 uLightMVP;\n"
            "void main() {\n"
            "    gl_Position = uLightMVP * vec4(aPosition, 1.0);\n"
            "}\n";

        const char* fs =
            "#version 300 es\n"
            "precision mediump float;\n"
            "void main() {\n"
            "}\n";

        depthProgram = gles::createProgram(vs, fs, nullptr, 0, "ShadowDepth_ES3");
        if (!depthProgram) return false;

        uLightMvpLoc = glGetUniformLocation(depthProgram, "uLightMVP");

        if (!allocateTargets(config.shadowResolution)) {
            return false;
        }

        initialized = true;
        return true;
    }

    bool ensureResolution(int desiredResolution) {
        if (!initialized) return false;
        if (desiredResolution == resolution && shadowFbo != 0) return true;
        return allocateTargets(desiredResolution);
    }

    void updateLightMatrix(const Vec3& focusPoint, const Vec3& lightDir, float orthoHalf = 22.0f) {
        activeOrthoHalf = orthoHalf;
        Vec3 dir = lightDir.normalized();
        float texelWorld = (orthoHalf * 2.0f) / static_cast<float>(resolution);
        Vec3 snappedFocus(
            std::floor(focusPoint.x / texelWorld) * texelWorld,
            0.0f,
            std::floor(focusPoint.z / texelWorld) * texelWorld
        );
        activeSnappedFocus = snappedFocus;

        Vec3 lightPos = snappedFocus + dir * 36.0f;
        Vec3 upVec = (std::fabs(dir.y) > 0.95f) ? Vec3(0.0f, 0.0f, 1.0f) : Vec3(0.0f, 1.0f, 0.0f);

        Mat4 lightView = lookAt(lightPos, snappedFocus, upVec);
        Mat4 lightProj = orthographic(-orthoHalf, orthoHalf, -orthoHalf, orthoHalf, 2.0f, 80.0f);
        lightViewProj = multiply(lightProj, lightView);
    }

    // Light-space caster sphere cull: skips shadow casters strictly outside the orthographic capture radius
    bool intersectsShadowVolume(const Vec3& worldCenter, float radius) const {
        float maxReach = activeOrthoHalf * 1.45f + radius;
        float dx = worldCenter.x - activeSnappedFocus.x;
        float dz = worldCenter.z - activeSnappedFocus.z;
        return (dx * dx + dz * dz) <= (maxReach * maxReach);
    }

    void beginShadowPass() const {
        if (!initialized || !shadowFbo) return;
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        glViewport(0, 0, resolution, resolution);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glClear(GL_DEPTH_BUFFER_BIT);

        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(2.0f, 4.0f);

        glUseProgram(depthProgram);
    }

    void setObjectModelMatrix(const Mat4& model) const {
        Mat4 lightMvp = multiply(lightViewProj, model);
        glUniformMatrix4fv(uLightMvpLoc, 1, GL_FALSE, lightMvp.m);
    }

    void endShadowPass() const {
        glDisable(GL_POLYGON_OFFSET_FILL);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    const Mat4& getLightViewProj() const { return lightViewProj; }
    GLuint getShadowTexture() const { return shadowDepthTex; }
    int getResolution() const { return resolution; }

    void shutdown() {
        destroyTargets();
        gles::deleteProgram(depthProgram);
        initialized = false;
    }
};

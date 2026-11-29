#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include "../../graphics/math3d.h"
#include "../../graphics/openGLES.h"

// Owns the UV torch shader and its procedural, cached surface texture.
// Texture generation/upload happens once in initialize(), never per frame.
class UVLightMaterialLibrary {
private:
    GLuint program = 0;
    GLuint bodyTexture = 0;
    GLint uMvp = -1, uModel = -1, uCamera = -1, uLightDir = -1;
    GLint uLightColor = -1, uAmbient = -1, uSampler = -1, uUvGlow = -1;

    static uint32_t hashPixel(uint32_t x, uint32_t y) {
        uint32_t h = x * 374761393u + y * 668265263u + 0x9E3779B9u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }

    bool createBodyTexture() {
        const int W = 128, H = 128;
        std::vector<uint8_t> pixels(static_cast<size_t>(W * H * 4));
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                const float noise = static_cast<float>(hashPixel(x, y) & 255u) / 255.0f;
                const float rib = 0.5f + 0.5f * std::sin((x + y * 0.55f) * 1.15f);
                float v = 0.72f + 0.13f * noise + 0.10f * rib;
                const int i = (y * W + x) * 4;
                pixels[i + 0] = static_cast<uint8_t>(std::min(255.0f, 255.0f * v * 0.92f));
                pixels[i + 1] = static_cast<uint8_t>(std::min(255.0f, 255.0f * v * 0.95f));
                pixels[i + 2] = static_cast<uint8_t>(std::min(255.0f, 255.0f * v));
                pixels[i + 3] = 255;
            }
        }
        glGenTextures(1, &bodyTexture);
        if (!bodyTexture) return false;
        glBindTexture(GL_TEXTURE_2D, bodyTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        return true;
    }

public:
    bool initialize() {
        if (program && bodyTexture) return true;
        const char* vs =
            "#version 300 es\n"
            "layout(location=0) in vec3 aPosition;\n"
            "layout(location=1) in vec3 aNormal;\n"
            "layout(location=2) in vec2 aUv;\n"
            "uniform mat4 uMVP; uniform mat4 uModel;\n"
            "out vec3 vWorld; out vec3 vNormal; out vec2 vUv;\n"
            "void main(){ vec4 w=uModel*vec4(aPosition,1.0); vWorld=w.xyz;"
            "vNormal=mat3(uModel)*aNormal; vUv=aUv; gl_Position=uMVP*vec4(aPosition,1.0); }\n";
        const char* fs =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec3 vWorld; in vec3 vNormal; in vec2 vUv;\n"
            "uniform vec3 uCamera; uniform vec3 uLightDir; uniform vec3 uLightColor; uniform vec3 uAmbient;\n"
            "uniform sampler2D uBodyTex; uniform float uUvGlow;\n"
            "out vec4 fragColor;\n"
            "void main(){ vec3 n=normalize(vNormal); vec3 l=normalize(uLightDir);"
            "vec3 v=normalize(uCamera-vWorld); float d=max(dot(n,l),0.0);"
            "vec3 tex=texture(uBodyTex,vUv*3.0).rgb;"
            "vec3 base=vec3(0.075,0.085,0.105)*tex;"
            "vec3 c=base*(uAmbient+uLightColor*(0.25+0.75*d));"
            "c+=vec3(0.30,0.18,0.65)*uUvGlow*0.22;"
            "fragColor=vec4(clamp(c,0.0,1.0),1.0); }\n";
        const gles::AttribBinding attribs[] = {
            {0, "aPosition"}, {1, "aNormal"}, {2, "aUv"}
        };
        program = gles::createProgram(vs, fs, attribs, 3, "UVLightMaterial");
        if (!program) return false;
        uMvp = glGetUniformLocation(program, "uMVP");
        uModel = glGetUniformLocation(program, "uModel");
        uCamera = glGetUniformLocation(program, "uCamera");
        uLightDir = glGetUniformLocation(program, "uLightDir");
        uLightColor = glGetUniformLocation(program, "uLightColor");
        uAmbient = glGetUniformLocation(program, "uAmbient");
        uSampler = glGetUniformLocation(program, "uBodyTex");
        uUvGlow = glGetUniformLocation(program, "uUvGlow");
        if (!createBodyTexture()) { shutdown(); return false; }
        return true;
    }

    void begin(const Mat4& mvp, const Mat4& model, const Vec3& camera,
               const Vec3& lightDir, const Vec3& lightColor, const Vec3& ambient,
               bool uvOn) const {
        glUseProgram(program);
        glUniformMatrix4fv(uMvp, 1, GL_FALSE, mvp.m);
        glUniformMatrix4fv(uModel, 1, GL_FALSE, model.m);
        glUniform3f(uCamera, camera.x, camera.y, camera.z);
        glUniform3f(uLightDir, lightDir.x, lightDir.y, lightDir.z);
        glUniform3f(uLightColor, lightColor.x, lightColor.y, lightColor.z);
        glUniform3f(uAmbient, ambient.x, ambient.y, ambient.z);
        glUniform1f(uUvGlow, uvOn ? 1.0f : 0.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, bodyTexture);
        glUniform1i(uSampler, 0);
    }

    void end() const {
        glBindTexture(GL_TEXTURE_2D, 0);
        glUseProgram(0);
    }

    void shutdown() {
        gles::deleteTexture(bodyTexture);
        gles::deleteProgram(program);
    }
};

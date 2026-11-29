#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include <cstdint>
#include "../../graphics/openGLES.h"
#include "../../graphics/math3d.h"

enum class EMFMaterialType {
    MattePlastic = 0,
    GlossPlastic = 1,
    RubberGrip   = 2,
    BrushedMetal = 3,
    GlassCover   = 4,
    LedLens      = 5,
    LcdScreen    = 6
};

struct EMFMaterialDef {
    Vec3 baseColor;
    float ambientStrength;
    float diffuseStrength;
    float specularStrength;
    float shininess;
    float rimStrength;
    float alpha;
    float textureInfluence;
    int textureIndex;

    EMFMaterialDef()
        : baseColor(0.14f, 0.15f, 0.17f),
          ambientStrength(0.36f),
          diffuseStrength(0.64f),
          specularStrength(0.25f),
          shininess(24.0f),
          rimStrength(0.14f),
          alpha(1.0f),
          textureInfluence(0.35f),
          textureIndex(0) {}

    EMFMaterialDef(
        const Vec3& color,
        float amb,
        float diff,
        float spec,
        float shine,
        float rim,
        float a,
        float texInf,
        int texIdx
    )
        : baseColor(color),
          ambientStrength(amb),
          diffuseStrength(diff),
          specularStrength(spec),
          shininess(shine),
          rimStrength(rim),
          alpha(a),
          textureInfluence(texInf),
          textureIndex(texIdx) {}
};

class EMFMaterialLibrary {
private:
    GLuint bodyProgram = 0;
    GLuint glowProgram = 0;

    GLuint textures[4] = {0, 0, 0, 0};

    GLint uMvpLoc = -1;
    GLint uModelLoc = -1;
    GLint uCameraPosLoc = -1;
    GLint uLightDirLoc = -1;
    GLint uLightColorLoc = -1;
    GLint uAmbientColorLoc = -1;
    GLint uBaseColorLoc = -1;
    GLint uMatParamsLoc = -1;
    GLint uExtraParamsLoc = -1;
    GLint uEmissiveLoc = -1;
    GLint uTexSamplerLoc = -1;

    GLint uGlowMvpLoc = -1;
    GLint uGlowColorLoc = -1;

    EMFMaterialDef presets[7];

    static uint32_t hash2D(uint32_t x, uint32_t y, uint32_t seed) {
        uint32_t h = x * 374761393u + y * 668265263u + seed * 1442695041u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }

    GLuint createTextureRGBA8(int width, int height, const std::vector<uint8_t>& rgba, GLenum wrapMode) {
        GLuint tex = 0;
        glGenTextures(1, &tex);
        if (!tex) return 0;

        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA8,
            width,
            height,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            rgba.data()
        );
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        return tex;
    }

    void generateProceduralTextures() {
        // Texture 0: Fine industrial ABS plastic micro-grain (128x128)
        {
            const int W = 128, H = 128;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    uint32_t n1 = hash2D(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 11u) & 0xFFu;
                    uint32_t n2 = hash2D(static_cast<uint32_t>(x >> 1), static_cast<uint32_t>(y >> 1), 29u) & 0xFFu;
                    float v = 0.86f + 0.14f * ((0.65f * n1 + 0.35f * n2) / 255.0f);
                    uint8_t c = static_cast<uint8_t>(clampf(v * 255.0f, 0.0f, 255.0f));
                    int idx = (y * W + x) * 4;
                    data[idx + 0] = c;
                    data[idx + 1] = c;
                    data[idx + 2] = static_cast<uint8_t>(std::min(255, static_cast<int>(c) + 3));
                    data[idx + 3] = 255;
                }
            }
            textures[0] = createTextureRGBA8(W, H, data, GL_REPEAT);
        }

        // Texture 1: Knurled rubber side-grip texture (128x128)
        {
            const int W = 128, H = 128;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    int cellX = x % 16;
                    int cellY = y % 16;
                    float dx = (cellX - 7.5f) / 7.5f;
                    float dy = (cellY - 7.5f) / 7.5f;
                    float bump = 1.0f - clampf(dx * dx + dy * dy, 0.0f, 1.0f);
                    uint32_t grain = hash2D(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 73u) & 0xFFu;
                    float shade = 0.72f + 0.24f * bump + 0.04f * (grain / 255.0f);
                    uint8_t c = static_cast<uint8_t>(clampf(shade * 255.0f, 0.0f, 255.0f));
                    int idx = (y * W + x) * 4;
                    data[idx + 0] = c;
                    data[idx + 1] = c;
                    data[idx + 2] = c;
                    data[idx + 3] = 255;
                }
            }
            textures[1] = createTextureRGBA8(W, H, data, GL_REPEAT);
        }

        // Texture 2: Anisotropic brushed metal texture for antenna & screws (128x128)
        {
            const int W = 128, H = 128;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                uint32_t rowStreak = hash2D(0u, static_cast<uint32_t>(y), 107u) & 0xFFu;
                for (int x = 0; x < W; ++x) {
                    uint32_t fine = hash2D(static_cast<uint32_t>(x >> 2), static_cast<uint32_t>(y), 131u) & 0xFFu;
                    float streak = 0.80f + 0.14f * (rowStreak / 255.0f) + 0.06f * (fine / 255.0f);
                    uint8_t c = static_cast<uint8_t>(clampf(streak * 255.0f, 0.0f, 255.0f));
                    int idx = (y * W + x) * 4;
                    data[idx + 0] = c;
                    data[idx + 1] = c;
                    data[idx + 2] = static_cast<uint8_t>(std::min(255, static_cast<int>(c) + 5));
                    data[idx + 3] = 255;
                }
            }
            textures[2] = createTextureRGBA8(W, H, data, GL_REPEAT);
        }

        // Texture 3: Backlit dark LCD display matrix (256x128)
        {
            const int W = 256, H = 128;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    float u = static_cast<float>(x) / (W - 1);
                    float v = static_cast<float>(y) / (H - 1);

                    float r = 10.0f;
                    float g = 28.0f;
                    float b = 34.0f;

                    float vx = (u - 0.5f) * 2.0f;
                    float vy = (v - 0.5f) * 2.0f;
                    float vig = 1.0f - 0.28f * (vx * vx + vy * vy);
                    r *= vig;
                    g *= vig;
                    b *= vig;

                    if ((x % 3 == 0) || (y % 3 == 0)) {
                        r *= 0.86f;
                        g *= 0.88f;
                        b *= 0.90f;
                    }

                    bool innerBorder =
                        ((x >= 8 && x <= W - 9) && (y == 8 || y == H - 9)) ||
                        ((y >= 8 && y <= H - 9) && (x == 8 || x == W - 9));
                    if (innerBorder) {
                        r = 45.0f;
                        g = 128.0f;
                        b = 148.0f;
                    }

                    if (y == 36 && x >= 14 && x <= W - 15) {
                        r = 38.0f;
                        g = 115.0f;
                        b = 135.0f;
                    }

                    if (y >= H - 22 && y <= H - 15 && x >= 18 && x <= W - 19) {
                        int relX = x - 18;
                        if (relX % 11 < 2) {
                            r = 52.0f;
                            g = 152.0f;
                            b = 175.0f;
                        }
                    }

                    int idx = (y * W + x) * 4;
                    data[idx + 0] = static_cast<uint8_t>(clampf(r, 0.0f, 255.0f));
                    data[idx + 1] = static_cast<uint8_t>(clampf(g, 0.0f, 255.0f));
                    data[idx + 2] = static_cast<uint8_t>(clampf(b, 0.0f, 255.0f));
                    data[idx + 3] = 255;
                }
            }
            textures[3] = createTextureRGBA8(W, H, data, GL_CLAMP_TO_EDGE);
        }
    }

    void initPresets() {
        presets[static_cast<int>(EMFMaterialType::MattePlastic)] = EMFMaterialDef(
            Vec3(0.15f, 0.16f, 0.18f), 0.38f, 0.62f, 0.18f, 16.0f, 0.15f, 1.0f, 0.45f, 0
        );
        presets[static_cast<int>(EMFMaterialType::GlossPlastic)] = EMFMaterialDef(
            Vec3(0.09f, 0.10f, 0.12f), 0.34f, 0.60f, 0.48f, 42.0f, 0.22f, 1.0f, 0.25f, 0
        );
        presets[static_cast<int>(EMFMaterialType::RubberGrip)] = EMFMaterialDef(
            Vec3(0.10f, 0.11f, 0.12f), 0.40f, 0.60f, 0.08f, 8.0f, 0.10f, 1.0f, 0.65f, 1
        );
        presets[static_cast<int>(EMFMaterialType::BrushedMetal)] = EMFMaterialDef(
            Vec3(0.72f, 0.75f, 0.80f), 0.36f, 0.64f, 0.85f, 64.0f, 0.30f, 1.0f, 0.40f, 2
        );
        presets[static_cast<int>(EMFMaterialType::GlassCover)] = EMFMaterialDef(
            Vec3(0.55f, 0.78f, 0.88f), 0.25f, 0.35f, 0.90f, 72.0f, 0.45f, 0.22f, 0.0f, 0
        );
        presets[static_cast<int>(EMFMaterialType::LedLens)] = EMFMaterialDef(
            Vec3(0.22f, 0.24f, 0.26f), 0.35f, 0.55f, 0.65f, 48.0f, 0.20f, 1.0f, 0.0f, 0
        );
        presets[static_cast<int>(EMFMaterialType::LcdScreen)] = EMFMaterialDef(
            Vec3(0.85f, 0.95f, 1.00f), 0.85f, 0.20f, 0.15f, 24.0f, 0.05f, 1.0f, 1.0f, 3
        );
    }

public:
    bool initialize() {
        const char* bodyVS =
            "#version 300 es\n"
            "layout(location = 0) in vec3 aPosition;\n"
            "layout(location = 1) in vec3 aNormal;\n"
            "layout(location = 2) in vec2 aTexCoord;\n"
            "uniform mat4 uMVP;\n"
            "uniform mat4 uModel;\n"
            "out vec3 vWorldPos;\n"
            "out vec3 vWorldNormal;\n"
            "out vec2 vTexCoord;\n"
            "void main() {\n"
            "    vec4 worldPos = uModel * vec4(aPosition, 1.0);\n"
            "    vWorldPos = worldPos.xyz;\n"
            "    vWorldNormal = mat3(uModel) * aNormal;\n"
            "    vTexCoord = aTexCoord;\n"
            "    gl_Position = uMVP * vec4(aPosition, 1.0);\n"
            "}\n";

        const char* bodyFS =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec3 vWorldPos;\n"
            "in vec3 vWorldNormal;\n"
            "in vec2 vTexCoord;\n"
            "uniform vec3 uCameraPos;\n"
            "uniform vec3 uLightDir;\n"
            "uniform vec3 uLightColor;\n"
            "uniform vec3 uAmbientColor;\n"
            "uniform vec3 uBaseColor;\n"
            "uniform vec4 uMatParams;\n"
            "uniform vec4 uExtraParams;\n"
            "uniform vec4 uEmissive;\n"
            "uniform sampler2D uTex;\n"
            "out vec4 fragColor;\n"
            "void main() {\n"
            "    vec3 n = normalize(vWorldNormal);\n"
            "    vec3 l = normalize(uLightDir);\n"
            "    vec3 v = normalize(uCameraPos - vWorldPos);\n"
            "    vec3 h = normalize(l + v);\n"
            "    vec3 texSample = texture(uTex, vTexCoord).rgb;\n"
            "    vec3 albedo = uBaseColor * mix(vec3(1.0), texSample, uExtraParams.z);\n"
            "    float diff = max(dot(n, l), 0.0);\n"
            "    float specAngle = max(dot(n, h), 0.0);\n"
            "    float spec = pow(specAngle, uMatParams.w) * uMatParams.z;\n"
            "    float fresnel = pow(1.0 - max(dot(n, v), 0.0), 3.0) * uExtraParams.x;\n"
            "    vec3 ambient = uAmbientColor * uMatParams.x;\n"
            "    vec3 diffuse = uLightColor * (uMatParams.y * diff);\n"
            "    vec3 specular = uLightColor * spec + vec3(0.55, 0.72, 0.92) * fresnel;\n"
            "    vec3 emissive = uEmissive.rgb * uEmissive.a;\n"
            "    vec3 color = albedo * (ambient + diffuse) + specular + emissive;\n"
            "    color = clamp(color, 0.0, 1.0);\n"
            "    fragColor = vec4(color, uExtraParams.y);\n"
            "}\n";

        const char* glowVS =
            "#version 300 es\n"
            "layout(location = 0) in vec3 aPosition;\n"
            "layout(location = 1) in vec2 aTexCoord;\n"
            "uniform mat4 uMVP;\n"
            "out vec2 vUv;\n"
            "void main() {\n"
            "    vUv = aTexCoord;\n"
            "    gl_Position = uMVP * vec4(aPosition, 1.0);\n"
            "}\n";

        const char* glowFS =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec2 vUv;\n"
            "uniform vec4 uGlowColor;\n"
            "out vec4 fragColor;\n"
            "void main() {\n"
            "    vec2 centered = (vUv - vec2(0.5)) * 2.0;\n"
            "    float r2 = dot(centered, centered);\n"
            "    float falloff = pow(max(1.0 - r2, 0.0), 2.4);\n"
            "    fragColor = vec4(uGlowColor.rgb * falloff, uGlowColor.a * falloff);\n"
            "}\n";

        bodyProgram = gles::createProgram(bodyVS, bodyFS, nullptr, 0, "EMFBodyShader_ES3");
        if (!bodyProgram) return false;

        glowProgram = gles::createProgram(glowVS, glowFS, nullptr, 0, "EMFGlowShader_ES3");
        if (!glowProgram) return false;

        uMvpLoc          = glGetUniformLocation(bodyProgram, "uMVP");
        uModelLoc        = glGetUniformLocation(bodyProgram, "uModel");
        uCameraPosLoc    = glGetUniformLocation(bodyProgram, "uCameraPos");
        uLightDirLoc     = glGetUniformLocation(bodyProgram, "uLightDir");
        uLightColorLoc   = glGetUniformLocation(bodyProgram, "uLightColor");
        uAmbientColorLoc = glGetUniformLocation(bodyProgram, "uAmbientColor");
        uBaseColorLoc    = glGetUniformLocation(bodyProgram, "uBaseColor");
        uMatParamsLoc    = glGetUniformLocation(bodyProgram, "uMatParams");
        uExtraParamsLoc  = glGetUniformLocation(bodyProgram, "uExtraParams");
        uEmissiveLoc     = glGetUniformLocation(bodyProgram, "uEmissive");
        uTexSamplerLoc   = glGetUniformLocation(bodyProgram, "uTex");

        uGlowMvpLoc      = glGetUniformLocation(glowProgram, "uMVP");
        uGlowColorLoc    = glGetUniformLocation(glowProgram, "uGlowColor");

        initPresets();
        generateProceduralTextures();

        for (int i = 0; i < 4; ++i) {
            if (textures[i] == 0) return false;
        }
        return true;
    }

    void beginBodyPass(
        const Mat4& mvp,
        const Mat4& model,
        const Vec3& cameraPos,
        const Vec3& lightDir,
        const Vec3& lightColor,
        const Vec3& ambientColor
    ) const {
        glUseProgram(bodyProgram);
        glUniformMatrix4fv(uMvpLoc, 1, GL_FALSE, mvp.m);
        glUniformMatrix4fv(uModelLoc, 1, GL_FALSE, model.m);
        glUniform3f(uCameraPosLoc, cameraPos.x, cameraPos.y, cameraPos.z);
        glUniform3f(uLightDirLoc, lightDir.x, lightDir.y, lightDir.z);
        glUniform3f(uLightColorLoc, lightColor.x, lightColor.y, lightColor.z);
        glUniform3f(uAmbientColorLoc, ambientColor.x, ambientColor.y, ambientColor.z);
        glUniform1i(uTexSamplerLoc, 0);
    }

    void bindMaterial(
        EMFMaterialType type,
        const Vec3& emissiveColor = Vec3(0.0f, 0.0f, 0.0f),
        float emissiveIntensity = 0.0f
    ) const {
        const EMFMaterialDef& mat = presets[static_cast<int>(type)];
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textures[mat.textureIndex]);

        glUniform3f(uBaseColorLoc, mat.baseColor.x, mat.baseColor.y, mat.baseColor.z);
        glUniform4f(uMatParamsLoc, mat.ambientStrength, mat.diffuseStrength, mat.specularStrength, mat.shininess);
        glUniform4f(uExtraParamsLoc, mat.rimStrength, mat.alpha, mat.textureInfluence, 0.0f);
        glUniform4f(uEmissiveLoc, emissiveColor.x, emissiveColor.y, emissiveColor.z, emissiveIntensity);
    }

    void beginGlowPass(const Mat4& mvp) const {
        glUseProgram(glowProgram);
        glUniformMatrix4fv(uGlowMvpLoc, 1, GL_FALSE, mvp.m);
    }

    void setGlowColor(const Vec3& color, float intensity) const {
        glUniform4f(uGlowColorLoc, color.x, color.y, color.z, intensity);
    }

    void shutdown() {
        glBindTexture(GL_TEXTURE_2D, 0);
        for (int i = 0; i < 4; ++i) {
            if (textures[i] != 0) {
                glDeleteTextures(1, &textures[i]);
                textures[i] = 0;
            }
        }
        gles::deleteProgram(bodyProgram);
        gles::deleteProgram(glowProgram);
    }
};

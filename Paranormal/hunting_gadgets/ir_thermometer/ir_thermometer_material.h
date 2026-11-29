#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include <cstdint>
#include "../../graphics/openGLES.h"
#include "../../graphics/math3d.h"

enum class IRMaterialType {
    IndustrialOrange = 0, // Fluke-style high-visibility safety orange ABS housing
    CharcoalRubber   = 1, // Dark charcoal ergonomic grip & front sensor cowling
    MatteTrigger     = 2, // Dark grey trigger & control buttons
    BrushedMetal     = 3, // Side machine screws & lens bezel ring
    InfraredLens     = 4, // Deep coated germanium/glass IR Fresnel lens
    LaserAperture    = 5, // Subtle red aiming laser emitter dot
    LcdScreen        = 6  // Grey-green backlit industrial LCD screen
};

struct IRMaterialDef {
    Vec3 baseColor;
    float ambientStrength;
    float diffuseStrength;
    float specularStrength;
    float shininess;
    float rimStrength;
    float alpha;
    float textureInfluence;
    int textureIndex;

    IRMaterialDef()
        : baseColor(0.95f, 0.42f, 0.05f),
          ambientStrength(0.38f),
          diffuseStrength(0.64f),
          specularStrength(0.28f),
          shininess(24.0f),
          rimStrength(0.16f),
          alpha(1.0f),
          textureInfluence(0.35f),
          textureIndex(0) {}

    IRMaterialDef(
        const Vec3& color,
        float amb, float diff, float spec, float shine,
        float rim, float a, float texInf, int texIdx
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

class IRThermometerMaterialLibrary {
private:
    GLuint bodyProgram = 0;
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

    IRMaterialDef presets[7];

    static uint32_t hash2D(uint32_t x, uint32_t y, uint32_t seed) {
        uint32_t h = x * 374761393u + y * 668265263u + seed * 1442695041u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }

    static GLuint createTextureRGBA8(int width, int height, const std::vector<uint8_t>& rgba, GLenum wrapMode) {
        GLuint tex = 0;
        glGenTextures(1, &tex);
        if (!tex) return 0;

        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        return tex;
    }

    void generateProceduralTextures() {
        // Texture 0: Textured industrial ABS plastic micro-grain
        {
            const int W = 128, H = 128;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    uint32_t n1 = hash2D(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 19u) & 0xFFu;
                    uint32_t n2 = hash2D(static_cast<uint32_t>(x >> 1), static_cast<uint32_t>(y >> 1), 43u) & 0xFFu;
                    float v = 0.87f + 0.13f * ((0.65f * n1 + 0.35f * n2) / 255.0f);
                    uint8_t c = static_cast<uint8_t>(clampf(v * 255.0f, 0.0f, 255.0f));
                    int idx = (y * W + x) * 4;
                    data[idx + 0] = c;
                    data[idx + 1] = c;
                    data[idx + 2] = c;
                    data[idx + 3] = 255;
                }
            }
            textures[0] = createTextureRGBA8(W, H, data, GL_REPEAT);
        }

        // Texture 1: Diamond-knurled rubber grip texture
        {
            const int W = 128, H = 128;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    int cx = x % 12;
                    int cy = y % 12;
                    float dx = (cx - 5.5f) / 5.5f;
                    float dy = (cy - 5.5f) / 5.5f;
                    float bump = 1.0f - clampf(std::fabs(dx) + std::fabs(dy), 0.0f, 1.0f);
                    float shade = 0.72f + 0.28f * bump;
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

        // Texture 2: Concentric Fresnel IR sensor lens rings
        {
            const int W = 128, H = 128;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    float u = (static_cast<float>(x) / (W - 1)) * 2.0f - 1.0f;
                    float v = (static_cast<float>(y) / (H - 1)) * 2.0f - 1.0f;
                    float r = std::sqrt(u * u + v * v);
                    float ring = 0.5f + 0.5f * std::cos(r * 28.0f);
                    float shade = (0.65f + 0.35f * ring) * (1.0f - 0.35f * clampf(r, 0.0f, 1.0f));
                    uint8_t c = static_cast<uint8_t>(clampf(shade * 255.0f, 0.0f, 255.0f));
                    int idx = (y * W + x) * 4;
                    data[idx + 0] = c;
                    data[idx + 1] = static_cast<uint8_t>(std::min(255, static_cast<int>(c) + 12));
                    data[idx + 2] = static_cast<uint8_t>(std::min(255, static_cast<int>(c) + 24));
                    data[idx + 3] = 255;
                }
            }
            textures[2] = createTextureRGBA8(W, H, data, GL_CLAMP_TO_EDGE);
        }

        // Texture 3: Light grey-green backlit industrial LCD screen (256x160)
        {
            const int W = 256, H = 160;
            std::vector<uint8_t> data(W * H * 4);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    float u = static_cast<float>(x) / (W - 1);
                    float v = static_cast<float>(y) / (H - 1);

                    // Classic grey-green reflective/backlit industrial thermometer LCD tone
                    float r = 42.0f;
                    float g = 58.0f;
                    float b = 48.0f;

                    float vx = (u - 0.5f) * 2.0f;
                    float vy = (v - 0.5f) * 2.0f;
                    float vig = 1.0f - 0.22f * (vx * vx + vy * vy);
                    r *= vig;
                    g *= vig;
                    b *= vig;

                    // Subtle LCD pixel grid
                    if ((x % 3 == 0) || (y % 3 == 0)) {
                        r *= 0.90f;
                        g *= 0.90f;
                        b *= 0.90f;
                    }

                    // Crisp inner LCD bezel frame & header/footer divider lines
                    bool border =
                        ((x >= 8 && x <= W - 9) && (y == 8 || y == H - 9)) ||
                        ((y >= 8 && y <= H - 9) && (x == 8 || x == W - 9));
                    if (border) {
                        r = 95.0f;
                        g = 135.0f;
                        b = 110.0f;
                    }

                    if ((y == 38 || y == H - 34) && x >= 14 && x <= W - 15) {
                        r = 82.0f;
                        g = 118.0f;
                        b = 96.0f;
                    }

                    // Battery icon outline in top-right of LCD
                    if (x >= W - 44 && x <= W - 16 && y >= 15 && y <= 29) {
                        bool batEdge = (x == W - 44 || x == W - 18 || y == 15 || y == 29) ||
                                       (x > W - 18 && y >= 19 && y <= 25);
                        if (batEdge || (x >= W - 41 && x <= W - 22 && y >= 18 && y <= 26 && ((x - (W - 41)) % 6 != 0))) {
                            r = 120.0f;
                            g = 175.0f;
                            b = 140.0f;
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
        // 0: Industrial Fluke-style safety orange housing
        presets[static_cast<int>(IRMaterialType::IndustrialOrange)] = IRMaterialDef(
            Vec3(0.95f, 0.39f, 0.05f), 0.42f, 0.68f, 0.28f, 26.0f, 0.18f, 1.0f, 0.35f, 0
        );
        // 1: Dark charcoal rubberized grip & front shroud
        presets[static_cast<int>(IRMaterialType::CharcoalRubber)] = IRMaterialDef(
            Vec3(0.11f, 0.12f, 0.13f), 0.38f, 0.62f, 0.12f, 12.0f, 0.12f, 1.0f, 0.55f, 1
        );
        // 2: Matte trigger & side buttons
        presets[static_cast<int>(IRMaterialType::MatteTrigger)] = IRMaterialDef(
            Vec3(0.16f, 0.17f, 0.19f), 0.38f, 0.62f, 0.32f, 32.0f, 0.16f, 1.0f, 0.25f, 0
        );
        // 3: Brushed steel screws & bezel
        presets[static_cast<int>(IRMaterialType::BrushedMetal)] = IRMaterialDef(
            Vec3(0.72f, 0.75f, 0.80f), 0.36f, 0.64f, 0.85f, 64.0f, 0.28f, 1.0f, 0.25f, 0
        );
        // 4: Coated germanium infrared Fresnel lens
        presets[static_cast<int>(IRMaterialType::InfraredLens)] = IRMaterialDef(
            Vec3(0.14f, 0.22f, 0.32f), 0.30f, 0.45f, 0.95f, 84.0f, 0.45f, 1.0f, 0.65f, 2
        );
        // 5: Subtle laser aperture
        presets[static_cast<int>(IRMaterialType::LaserAperture)] = IRMaterialDef(
            Vec3(0.92f, 0.12f, 0.10f), 0.45f, 0.45f, 0.50f, 32.0f, 0.10f, 1.0f, 0.0f, 0
        );
        // 6: Grey-green backlit LCD panel
        presets[static_cast<int>(IRMaterialType::LcdScreen)] = IRMaterialDef(
            Vec3(0.76f, 0.92f, 0.82f), 0.85f, 0.22f, 0.18f, 28.0f, 0.06f, 1.0f, 1.0f, 3
        );
    }

public:
    bool initialize() {
        const char* vs =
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

        const char* fs =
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
            "    float spec = pow(max(dot(n, h), 0.0), uMatParams.w) * uMatParams.z;\n"
            "    float fresnel = pow(1.0 - max(dot(n, v), 0.0), 3.0) * uExtraParams.x;\n"
            "    vec3 ambient = uAmbientColor * uMatParams.x;\n"
            "    vec3 diffuse = uLightColor * (uMatParams.y * diff);\n"
            "    vec3 specular = uLightColor * spec + vec3(0.65, 0.78, 0.92) * fresnel;\n"
            "    vec3 emissive = uEmissive.rgb * uEmissive.a;\n"
            "    vec3 color = clamp(albedo * (ambient + diffuse) + specular + emissive, 0.0, 1.0);\n"
            "    fragColor = vec4(color, uExtraParams.y);\n"
            "}\n";

        bodyProgram = gles::createProgram(vs, fs, nullptr, 0, "IRThermometerShader_ES3");
        if (!bodyProgram) return false;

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

        initPresets();
        generateProceduralTextures();

        for (int i = 0; i < 4; ++i) {
            if (textures[i] == 0) return false;
        }
        return true;
    }

    void beginPass(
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
        IRMaterialType type,
        const Vec3& emissiveColor = Vec3(0.0f, 0.0f, 0.0f),
        float emissiveIntensity = 0.0f
    ) const {
        const IRMaterialDef& mat = presets[static_cast<int>(type)];
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textures[mat.textureIndex]);

        glUniform3f(uBaseColorLoc, mat.baseColor.x, mat.baseColor.y, mat.baseColor.z);
        glUniform4f(uMatParamsLoc, mat.ambientStrength, mat.diffuseStrength, mat.specularStrength, mat.shininess);
        glUniform4f(uExtraParamsLoc, mat.rimStrength, mat.alpha, mat.textureInfluence, 0.0f);
        glUniform4f(uEmissiveLoc, emissiveColor.x, emissiveColor.y, emissiveColor.z, emissiveIntensity);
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
    }
};

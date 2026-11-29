#pragma once
#include <GLES3/gl3.h>
#include "openGLES.h"
#include "graphics_config.h"

class ColorGradingPass {
private:
    GLuint program = 0;

    GLint uSceneTexLoc = -1;
    GLint uBloomTexLoc = -1;
    GLint uBloomParamsLoc = -1;       // x: enabled (0/1), y: intensity
    GLint uToneParamsLoc = -1;        // x: toneMapEnabled, y: exposure, z: contrast, w: saturation
    GLint uShadowTintLoc = -1;
    GLint uHighlightTintLoc = -1;
    GLint uVignetteParamsLoc = -1;    // x: enabled, y: radius, z: softness, w: intensity
    GLint uFilmParamsLoc = -1;        // x: grainIntensity, y: time, z: caStrength, w: colorGradingEnabled

public:
    bool initialize() {
        const char* vs =
            "#version 300 es\n"
            "layout(location = 0) in vec2 aPosition;\n"
            "layout(location = 1) in vec2 aTexCoord;\n"
            "out vec2 vUv;\n"
            "void main() {\n"
            "    vUv = aTexCoord;\n"
            "    gl_Position = vec4(aPosition, 0.0, 1.0);\n"
            "}\n";

        const char* fs =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec2 vUv;\n"
            "uniform sampler2D uSceneTex;\n"
            "uniform sampler2D uBloomTex;\n"
            "uniform vec2 uBloomParams;\n"
            "uniform vec4 uToneParams;\n"
            "uniform vec3 uShadowTint;\n"
            "uniform vec3 uHighlightTint;\n"
            "uniform vec4 uVignetteParams;\n"
            "uniform vec4 uFilmParams;\n"
            "out vec4 fragColor;\n"
            "\n"
            "// ACES fitted filmic tone-mapping curve\n"
            "vec3 acesFilmic(vec3 x) {\n"
            "    float a = 2.51;\n"
            "    float b = 0.03;\n"
            "    float c = 2.43;\n"
            "    float d = 0.59;\n"
            "    float e = 0.14;\n"
            "    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);\n"
            "}\n"
            "\n"
            "float hashGrain(vec2 p, float t) {\n"
            "    vec3 p3 = fract(vec3(p.xyx) * 0.1031 + t * 0.071);\n"
            "    p3 += dot(p3, p3.yzx + 33.33);\n"
            "    return fract((p3.x + p3.y) * p3.z) - 0.5;\n"
            "}\n"
            "\n"
            "void main() {\n"
            "    vec2 centered = vUv - vec2(0.5);\n"
            "    float dist2 = dot(centered, centered);\n"
            "\n"
            "    // Sample scene (with optional ultra-subtle edge chromatic dispersion)\n"
            "    vec3 linearColor;\n"
            "    if (uFilmParams.z > 0.00001) {\n"
            "        vec2 offset = centered * dist2 * uFilmParams.z;\n"
            "        float r = texture(uSceneTex, vUv + offset).r;\n"
            "        float g = texture(uSceneTex, vUv).g;\n"
            "        float b = texture(uSceneTex, vUv - offset).b;\n"
            "        linearColor = vec3(r, g, b);\n"
            "    } else {\n"
            "        linearColor = texture(uSceneTex, vUv).rgb;\n"
            "    }\n"
            "\n"
            "    // Additive bloom composition\n"
            "    if (uBloomParams.x > 0.5) {\n"
            "        vec3 bloom = texture(uBloomTex, vUv).rgb;\n"
            "        linearColor += bloom * uBloomParams.y;\n"
            "    }\n"
            "\n"
            "    // Exposure & ACES filmic tone mapping\n"
            "    linearColor *= uToneParams.y;\n"
            "    if (uToneParams.x > 0.5) {\n"
            "        linearColor = acesFilmic(linearColor);\n"
            "    } else {\n"
            "        linearColor = clamp(linearColor, 0.0, 1.0);\n"
            "    }\n"
            "\n"
            "    // Single linear -> sRGB gamma encoding\n"
            "    vec3 graded = pow(max(linearColor, vec3(0.0)), vec3(1.0 / 2.2));\n"
            "\n"
            "    // Psychological horror cinematic color grading (cool shadows, balanced neutral highlights)\n"
            "    if (uFilmParams.w > 0.5) {\n"
            "        float luma = dot(graded, vec3(0.2126, 0.7152, 0.0722));\n"
            "        vec3 tint = mix(uShadowTint, uHighlightTint, smoothstep(0.15, 0.85, luma));\n"
            "        graded *= tint;\n"
            "\n"
            "        // Contrast around mid-gray\n"
            "        graded = (graded - 0.5) * uToneParams.z + 0.5;\n"
            "\n"
            "        // Controlled desaturation\n"
            "        float gLuma = dot(graded, vec3(0.2126, 0.7152, 0.0722));\n"
            "        graded = mix(vec3(gLuma), graded, uToneParams.w);\n"
            "    }\n"
            "\n"
            "    // Smooth radial vignette (preserves corner visibility without crushing to pure black)\n"
            "    if (uVignetteParams.x > 0.5) {\n"
            "        float radDist = length(centered * vec2(1.15, 1.0));\n"
            "        float vig = smoothstep(uVignetteParams.y, uVignetteParams.y - uVignetteParams.z, radDist);\n"
            "        float vigFactor = mix(1.0 - uVignetteParams.w, 1.0, vig);\n"
            "        graded *= vigFactor;\n"
            "    }\n"
            "\n"
            "    // Subtle animated film grain\n"
            "    if (uFilmParams.x > 0.0001) {\n"
            "        float grain = hashGrain(gl_FragCoord.xy, uFilmParams.y) * uFilmParams.x;\n"
            "        graded += vec3(grain);\n"
            "    }\n"
            "\n"
            "    fragColor = vec4(clamp(graded, 0.0, 1.0), 1.0);\n"
            "}\n";

        program = gles::createProgram(vs, fs, nullptr, 0, "ColorGrading_ES3");
        if (!program) return false;

        uSceneTexLoc       = glGetUniformLocation(program, "uSceneTex");
        uBloomTexLoc       = glGetUniformLocation(program, "uBloomTex");
        uBloomParamsLoc    = glGetUniformLocation(program, "uBloomParams");
        uToneParamsLoc     = glGetUniformLocation(program, "uToneParams");
        uShadowTintLoc     = glGetUniformLocation(program, "uShadowTint");
        uHighlightTintLoc  = glGetUniformLocation(program, "uHighlightTint");
        uVignetteParamsLoc = glGetUniformLocation(program, "uVignetteParams");
        uFilmParamsLoc     = glGetUniformLocation(program, "uFilmParams");

        return true;
    }

    void render(
        GLuint sceneTexture,
        GLuint bloomTexture,
        const GraphicsConfig& config,
        float timeSeconds,
        GLuint fullscreenQuadVao
    ) const {
        if (!program || !sceneTexture || !fullscreenQuadVao) return;

        glUseProgram(program);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sceneTexture);
        glUniform1i(uSceneTexLoc, 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, bloomTexture ? bloomTexture : sceneTexture);
        glUniform1i(uBloomTexLoc, 1);

        bool useBloom = config.bloomEnabled && (bloomTexture != 0);
        glUniform2f(uBloomParamsLoc, useBloom ? 1.0f : 0.0f, config.bloomIntensity);

        glUniform4f(
            uToneParamsLoc,
            config.toneMappingEnabled ? 1.0f : 0.0f,
            config.exposure,
            config.contrast,
            config.saturation
        );

        glUniform3f(uShadowTintLoc, config.shadowTint.x, config.shadowTint.y, config.shadowTint.z);
        glUniform3f(uHighlightTintLoc, config.highlightTint.x, config.highlightTint.y, config.highlightTint.z);

        glUniform4f(
            uVignetteParamsLoc,
            config.vignetteEnabled ? 1.0f : 0.0f,
            config.vignetteRadius,
            config.vignetteSoftness,
            config.vignetteIntensity
        );

        glUniform4f(
            uFilmParamsLoc,
            config.filmGrainEnabled ? config.filmGrainIntensity : 0.0f,
            timeSeconds,
            config.chromaticAberrationEnabled ? config.chromaticAberrationStrength : 0.0f,
            config.colorGradingEnabled ? 1.0f : 0.0f
        );

        glBindVertexArray(fullscreenQuadVao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void shutdown() {
        gles::deleteProgram(program);
    }
};

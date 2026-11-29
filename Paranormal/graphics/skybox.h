#pragma once
#include <GLES3/gl3.h>
#include <cmath>
#include "openGLES.h"
#include "math3d.h"
#include "graphics_config.h"

struct SkyboxMaterial {
    Vec3 zenithColor  = Vec3(0.015f, 0.026f, 0.052f); // Deep atmospheric night zenith
    Vec3 midSkyColor  = Vec3(0.032f, 0.052f, 0.088f); // Cold midnight blue-slate
    Vec3 horizonColor = Vec3(0.068f, 0.095f, 0.132f); // Misty moonlit horizon
    Vec3 moonColor    = Vec3(0.76f, 0.85f, 1.00f);
    float moonGlowStrength = 0.38f;
};

class SkyboxRenderer {
private:
    GLuint program = 0;
    GLuint vao = 0;
    GLuint vbo = 0;

    GLint uZenithLoc = -1;
    GLint uMidSkyLoc = -1;
    GLint uHorizonLoc = -1;
    GLint uFogColorLoc = -1;
    GLint uHorizonBlendLoc = -1;
    GLint uMoonDirLoc = -1;
    GLint uMoonColorLoc = -1;
    GLint uMoonGlowLoc = -1;
    GLint uTimeLoc = -1;
    GLint uForwardLoc = -1;
    GLint uRightLoc = -1;
    GLint uUpLoc = -1;
    GLint uTanHalfFovLoc = -1;
    GLint uAspectLoc = -1;

public:
    SkyboxMaterial material;

    bool initialize() {
        const char* vs =
            "#version 300 es\n"
            "layout(location = 0) in vec2 aPosition;\n"
            "out vec2 vNdc;\n"
            "void main() {\n"
            "    vNdc = aPosition;\n"
            "    gl_Position = vec4(aPosition, 1.0, 1.0);\n"
            "}\n";

        const char* fs =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec2 vNdc;\n"
            "uniform vec3 uZenith;\n"
            "uniform vec3 uMidSky;\n"
            "uniform vec3 uHorizon;\n"
            "uniform vec3 uFogColor;\n"
            "uniform float uHorizonBlend;\n"
            "uniform vec3 uMoonDir;\n"
            "uniform vec3 uMoonColor;\n"
            "uniform float uMoonGlow;\n"
            "uniform float uTime;\n"
            "uniform vec3 uForward;\n"
            "uniform vec3 uRight;\n"
            "uniform vec3 uUp;\n"
            "uniform float uTanHalfFov;\n"
            "uniform float uAspect;\n"
            "out vec4 fragColor;\n"
            "\n"
            "float hash21(vec2 p) {\n"
            "    p = fract(p * vec2(123.34, 456.21));\n"
            "    p += dot(p, p + 45.32);\n"
            "    return fract(p.x * p.y);\n"
            "}\n"
            "\n"
            "float noise2D(vec2 p) {\n"
            "    vec2 i = floor(p);\n"
            "    vec2 f = fract(p);\n"
            "    vec2 u = f * f * (3.0 - 2.0 * f);\n"
            "    float a = hash21(i);\n"
            "    float b = hash21(i + vec2(1.0, 0.0));\n"
            "    float c = hash21(i + vec2(0.0, 1.0));\n"
            "    float d = hash21(i + vec2(1.0, 1.0));\n"
            "    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);\n"
            "}\n"
            "\n"
            "void main() {\n"
            "    vec3 rayDir = normalize(\n"
            "        uForward +\n"
            "        uRight * (vNdc.x * uAspect * uTanHalfFov) +\n"
            "        uUp * (vNdc.y * uTanHalfFov)\n"
            "    );\n"
            "    float elevation = rayDir.y;\n"
            "    vec3 horizonBase = mix(uHorizon, uFogColor, uHorizonBlend);\n"
            "    vec3 sky;\n"
            "    if (elevation >= 0.0) {\n"
            "        float t1 = smoothstep(0.0, 0.28, elevation);\n"
            "        float t2 = smoothstep(0.20, 0.90, elevation);\n"
            "        sky = mix(horizonBase, uMidSky, t1);\n"
            "        sky = mix(sky, uZenith, t2);\n"
            "\n"
            "        // Subtle drifting high-altitude night cloud wisps\n"
            "        vec2 cloudUv = rayDir.xz / (elevation + 0.25) * 1.4 + vec2(uTime * 0.008, uTime * 0.004);\n"
            "        float c1 = noise2D(cloudUv);\n"
            "        float c2 = noise2D(cloudUv * 2.3 + vec2(3.1, 1.7));\n"
            "        float clouds = smoothstep(0.48, 0.85, c1 * 0.65 + c2 * 0.35) * smoothstep(0.02, 0.25, elevation);\n"
            "        sky += vec3(0.025, 0.036, 0.055) * clouds * (1.0 - uHorizonBlend * 0.5);\n"
            "    } else {\n"
            "        float tDown = smoothstep(0.0, -0.22, elevation);\n"
            "        sky = mix(horizonBase, uFogColor, tDown);\n"
            "    }\n"
            "\n"
            "    // Moon disc & atmospheric scatter halo\n"
            "    vec3 moonD = normalize(uMoonDir);\n"
            "    float moonDot = max(dot(rayDir, moonD), 0.0);\n"
            "    float halo = pow(moonDot, 10.0) * uMoonGlow * (1.0 - uHorizonBlend * 0.45);\n"
            "    float moonDisc = smoothstep(0.9982, 0.9994, moonDot) * (1.0 - uHorizonBlend * 0.65);\n"
            "    sky += uMoonColor * (halo + moonDisc * 1.35);\n"
            "\n"
            "    fragColor = vec4(sky, 1.0);\n"
            "}\n";

        program = gles::createProgram(vs, fs, nullptr, 0, "HorrorSkybox_ES3");
        if (!program) return false;

        uZenithLoc       = glGetUniformLocation(program, "uZenith");
        uMidSkyLoc       = glGetUniformLocation(program, "uMidSky");
        uHorizonLoc      = glGetUniformLocation(program, "uHorizon");
        uFogColorLoc     = glGetUniformLocation(program, "uFogColor");
        uHorizonBlendLoc = glGetUniformLocation(program, "uHorizonBlend");
        uMoonDirLoc      = glGetUniformLocation(program, "uMoonDir");
        uMoonColorLoc    = glGetUniformLocation(program, "uMoonColor");
        uMoonGlowLoc     = glGetUniformLocation(program, "uMoonGlow");
        uTimeLoc         = glGetUniformLocation(program, "uTime");
        uForwardLoc      = glGetUniformLocation(program, "uForward");
        uRightLoc        = glGetUniformLocation(program, "uRight");
        uUpLoc           = glGetUniformLocation(program, "uUp");
        uTanHalfFovLoc   = glGetUniformLocation(program, "uTanHalfFov");
        uAspectLoc       = glGetUniformLocation(program, "uAspect");

        const GLfloat quad[] = {
            -1.0f, -1.0f,
             1.0f, -1.0f,
            -1.0f,  1.0f,
             1.0f,  1.0f
        };

        vao = gles::createVertexArray();
        vbo = gles::createBuffer(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
        if (!vao || !vbo) return false;

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        return true;
    }

    void render(
        const Vec3& forward,
        const Vec3& right,
        const Vec3& up,
        float fovRadians,
        float aspect,
        const Vec3& moonDirection,
        const AtmosphereSettings& atmosphere,
        float timeSeconds
    ) {
        if (!program || !vao) return;

        // Render at the far plane. Existing opaque geometry has depth < 1 and
        // is rejected by LEQUAL; untouched background pixels remain at depth 1.
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);

        glUseProgram(program);

        glUniform3f(uZenithLoc, material.zenithColor.x, material.zenithColor.y, material.zenithColor.z);
        glUniform3f(uMidSkyLoc, material.midSkyColor.x, material.midSkyColor.y, material.midSkyColor.z);
        glUniform3f(uHorizonLoc, material.horizonColor.x, material.horizonColor.y, material.horizonColor.z);
        glUniform3f(uFogColorLoc, atmosphere.fogColor.x, atmosphere.fogColor.y, atmosphere.fogColor.z);
        glUniform1f(uHorizonBlendLoc, atmosphere.horizonBlend);
        glUniform3f(uMoonDirLoc, moonDirection.x, moonDirection.y, moonDirection.z);
        glUniform3f(uMoonColorLoc, material.moonColor.x, material.moonColor.y, material.moonColor.z);
        glUniform1f(uMoonGlowLoc, material.moonGlowStrength);
        glUniform1f(uTimeLoc, timeSeconds);

        glUniform3f(uForwardLoc, forward.x, forward.y, forward.z);
        glUniform3f(uRightLoc, right.x, right.y, right.z);
        glUniform3f(uUpLoc, up.x, up.y, up.z);
        glUniform1f(uTanHalfFovLoc, std::tan(fovRadians * 0.5f));
        glUniform1f(uAspectLoc, aspect);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);

        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }

    void shutdown() {
        gles::deleteVertexArray(vao);
        gles::deleteBuffer(vbo);
        gles::deleteProgram(program);
    }
};

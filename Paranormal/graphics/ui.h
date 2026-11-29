#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "openGLES.h"
#include "responsive_layout.h"
#include "text_renderer.h"
#include "graphics_config.h"
#include "../Core/pause_system.h"
#include "../player/touch.h"
#include "../player/interaction.h"
#include "../player/controller.h"
#include "../hunting_gadgets/emf_metre/emf.h"
#include "../hunting_gadgets/ir_thermometer/ir_thermometer.h"
#include "../hunting_gadgets/uv_light/uv_light.h"
#include "../World/21st_street/systems/interaction_system.h"
#include "../ghosts/ghost_manager.h"
#include "../investigation/journal_ui.h"
#include "../investigation/ghost_database.h"

class UIRenderer {
private:
    struct UIVertex {
        float x, y;
        float r, g, b, a;
    };

    GLuint program = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizeiptr vboCapacityBytes = 0;
    GLint uViewportSizeLoc = -1;

    float viewportW = 1600.0f;
    float viewportH = 720.0f;
    ResponsiveLayout responsiveLayout;

    std::vector<UIVertex> triVertices;
    std::vector<UIVertex> lineVertices;

    void addRect(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
        triVertices.push_back({x0, y0, r, g, b, a});
        triVertices.push_back({x0, y1, r, g, b, a});
        triVertices.push_back({x1, y1, r, g, b, a});

        triVertices.push_back({x0, y0, r, g, b, a});
        triVertices.push_back({x1, y1, r, g, b, a});
        triVertices.push_back({x1, y0, r, g, b, a});
    }

    void addRoundedPanel(
        float x0, float y0, float x1, float y1,
        float radius,
        float r, float g, float b, float a
    ) {
        float maxR = std::min((x1 - x0) * 0.5f, (y1 - y0) * 0.5f);
        float rad = std::min(radius, maxR);
        if (rad <= 0.5f) {
            addRect(x0, y0, x1, y1, r, g, b, a);
            return;
        }

        addRect(x0 + rad, y0, x1 - rad, y1, r, g, b, a);
        addRect(x0, y0 + rad, x0 + rad, y1 - rad, r, g, b, a);
        addRect(x1 - rad, y0 + rad, x1, y1 - rad, r, g, b, a);

        const int segs = 10;
        const float halfPi = 1.57079632679f;
        struct Corner { float cx, cy, startAngle; };
        Corner corners[4] = {
            {x1 - rad, y1 - rad, 0.0f},
            {x0 + rad, y1 - rad, halfPi},
            {x0 + rad, y0 + rad, halfPi * 2.0f},
            {x1 - rad, y0 + rad, halfPi * 3.0f}
        };

        for (int c = 0; c < 4; ++c) {
            for (int i = 0; i < segs; ++i) {
                float a0 = corners[c].startAngle + (halfPi * i) / segs;
                float a1 = corners[c].startAngle + (halfPi * (i + 1)) / segs;
                triVertices.push_back({corners[c].cx, corners[c].cy, r, g, b, a});
                triVertices.push_back({corners[c].cx + std::cos(a1) * rad, corners[c].cy + std::sin(a1) * rad, r, g, b, a});
                triVertices.push_back({corners[c].cx + std::cos(a0) * rad, corners[c].cy + std::sin(a0) * rad, r, g, b, a});
            }
        }
    }

    void addRoundedOutline(
        float x0, float y0, float x1, float y1,
        float radius,
        float r, float g, float b, float a
    ) {
        float maxR = std::min((x1 - x0) * 0.5f, (y1 - y0) * 0.5f);
        float rad = std::min(radius, maxR);
        const int segs = 10;
        const float halfPi = 1.57079632679f;

        struct Corner { float cx, cy, startAngle; };
        Corner corners[4] = {
            {x1 - rad, y1 - rad, 0.0f},
            {x0 + rad, y1 - rad, halfPi},
            {x0 + rad, y0 + rad, halfPi * 2.0f},
            {x1 - rad, y0 + rad, halfPi * 3.0f}
        };

        std::vector<UIVertex> pts;
        pts.reserve(4 * (segs + 1));
        for (int c = 0; c < 4; ++c) {
            for (int i = 0; i <= segs; ++i) {
                float ang = corners[c].startAngle + (halfPi * i) / segs;
                pts.push_back({
                    corners[c].cx + std::cos(ang) * rad,
                    corners[c].cy + std::sin(ang) * rad,
                    r, g, b, a
                });
            }
        }

        for (size_t i = 0; i < pts.size(); ++i) {
            size_t next = (i + 1) % pts.size();
            lineVertices.push_back(pts[i]);
            lineVertices.push_back(pts[next]);
        }
    }

    void addFilledCircle(
        float cx, float cy, float radius,
        int segments,
        float r, float g, float b, float a
    ) {
        const float twoPi = 6.28318530718f;
        for (int i = 0; i < segments; ++i) {
            float a0 = (twoPi * i) / segments;
            float a1 = (twoPi * (i + 1)) / segments;
            triVertices.push_back({cx, cy, r, g, b, a});
            triVertices.push_back({cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, r, g, b, a});
            triVertices.push_back({cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, r, g, b, a});
        }
    }

    void addCircleOutline(
        float cx, float cy, float radius,
        int segments,
        float r, float g, float b, float a
    ) {
        const float twoPi = 6.28318530718f;
        for (int i = 0; i < segments; ++i) {
            float a0 = (twoPi * i) / segments;
            float a1 = (twoPi * (i + 1)) / segments;
            lineVertices.push_back({cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, r, g, b, a});
            lineVertices.push_back({cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, r, g, b, a});
        }
    }

    void addLine(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
        lineVertices.push_back({x0, y0, r, g, b, a});
        lineVertices.push_back({x1, y1, r, g, b, a});
    }

    void drawStyledButton(const TouchRect& rect, float rad, float uiScale, bool active, bool pressed, bool warmAccent = false) {
        addRoundedPanel(
            rect.x0 + 3.0f * uiScale, rect.y0 + 4.0f * uiScale,
            rect.x1 + 3.0f * uiScale, rect.y1 + 4.0f * uiScale,
            rad, 0.01f, 0.02f, 0.04f, 0.48f
        );

        float ar = warmAccent ? 0.42f : 0.10f;
        float ag = warmAccent ? 0.20f : 0.25f;
        float ab = warmAccent ? 0.06f : 0.42f;

        if (pressed) {
            addRoundedPanel(rect.x0, rect.y0, rect.x1, rect.y1, rad, ar + 0.14f, ag + 0.12f, ab + 0.10f, 0.92f);
        } else if (active) {
            addRoundedPanel(rect.x0, rect.y0, rect.x1, rect.y1, rad, ar, ag, ab, 0.88f);
        } else {
            addRoundedPanel(rect.x0, rect.y0, rect.x1, rect.y1, rad, 0.05f, 0.11f, 0.19f, 0.80f);
        }

        float tr = warmAccent ? 1.00f : (active ? 0.58f : 0.38f);
        float tg = warmAccent ? 0.58f : (active ? 0.88f : 0.70f);
        float tb = warmAccent ? 0.20f : 1.00f;

        addRoundedPanel(
            rect.x0 + 12.0f * uiScale, rect.y0 + 6.0f * uiScale,
            rect.x1 - 12.0f * uiScale, rect.y0 + 10.0f * uiScale,
            2.5f * uiScale, tr, tg, tb, active ? 0.90f : 0.48f
        );

        addRoundedOutline(
            rect.x0, rect.y0, rect.x1, rect.y1, rad,
            tr, tg, tb, active ? 0.95f : 0.75f
        );
    }

    void flushGeometry() {
        if (!program || !vao || !vbo) return;

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, static_cast<GLsizei>(viewportW), static_cast<GLsizei>(viewportH));
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glUseProgram(program);
        glUniform2f(uViewportSizeLoc, viewportW, viewportH);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);

        if (!triVertices.empty()) {
            GLsizeiptr triBytes = static_cast<GLsizeiptr>(triVertices.size() * sizeof(UIVertex));
            if (triBytes > vboCapacityBytes) {
                vboCapacityBytes = triBytes * 2;
                glBufferData(GL_ARRAY_BUFFER, vboCapacityBytes, nullptr, GL_DYNAMIC_DRAW);
            }
            glBufferSubData(GL_ARRAY_BUFFER, 0, triBytes, triVertices.data());
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(triVertices.size()));
        }

        if (!lineVertices.empty()) {
            GLsizeiptr lineBytes = static_cast<GLsizeiptr>(lineVertices.size() * sizeof(UIVertex));
            if (lineBytes > vboCapacityBytes) {
                vboCapacityBytes = lineBytes * 2;
                glBufferData(GL_ARRAY_BUFFER, vboCapacityBytes, nullptr, GL_DYNAMIC_DRAW);
            }
            glLineWidth(2.0f);
            glBufferSubData(GL_ARRAY_BUFFER, 0, lineBytes, lineVertices.data());
            glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lineVertices.size()));
        }

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

public:
    void setViewportForFrontEnd(float w, float h) { viewportW = std::max(1.0f,w); viewportH = std::max(1.0f,h); }

    void renderFrontEnd(int screen, QualityPreset preset, TextRenderer& textRenderer) {
        viewportW = std::max(1.0f, viewportW);
        viewportH = std::max(1.0f, viewportH);
        responsiveLayout.update(viewportW, viewportH);
        const float scale = responsiveLayout.scale();
        const float cx = viewportW * 0.5f;
        const float cy = viewportH * 0.5f;
        triVertices.clear();
        lineVertices.clear();
        addRect(0, 0, viewportW, viewportH, 0.012f, 0.020f, 0.032f, 1.0f);
        addRect(0, 0, viewportW * 0.43f, viewportH, 0.018f, 0.035f, 0.052f, 0.98f);
        addRect(viewportW * 0.43f, 0, viewportW * 0.435f, viewportH, 0.36f, 0.19f, 0.08f, 0.9f);
        addRect(cx - 330*scale, cy - 250*scale, cx + 330*scale, cy + 250*scale, 0.025f, 0.045f, 0.064f, 0.94f);
        addRoundedOutline(cx - 330*scale, cy - 250*scale, cx + 330*scale, cy + 250*scale, 14*scale, 0.24f, 0.38f, 0.45f, 0.8f);
        const float bw = 300*scale, bh = 62*scale, gap = 17*scale;
        float y1 = cy - 42*scale;
        if (screen == 0) {
            drawStyledButton(TouchRect(cx-bw/2,y1-bh/2,cx+bw/2,y1+bh/2),10*scale,scale,true,false,true);
            drawStyledButton(TouchRect(cx-bw/2,y1+bh/2+gap,cx+bw/2,y1+bh*1.5f+gap),10*scale,scale,false,false);
            drawStyledButton(TouchRect(cx-bw/2,y1+bh*1.5f+gap*2,cx+bw/2,y1+bh*2.5f+gap*2),10*scale,scale,false,false);
        } else if (screen == 1) {
            addRoundedPanel(cx-260*scale,cy-105*scale,cx+260*scale,cy+35*scale,12*scale,0.045f,0.075f,0.09f,1.0f);
            addRoundedOutline(cx-260*scale,cy-105*scale,cx+260*scale,cy+35*scale,12*scale,0.30f,0.45f,0.48f,0.9f);
            drawStyledButton(TouchRect(cx-145*scale,cy+65*scale,cx+145*scale,cy+65*scale+bh),10*scale,scale,true,false,true);
            drawStyledButton(TouchRect(cx-145*scale,cy+145*scale,cx+145*scale,cy+145*scale+bh),10*scale,scale,false,false);
        } else {
            addRoundedPanel(cx-260*scale,cy-125*scale,cx+260*scale,cy+25*scale,12*scale,0.045f,0.075f,0.09f,1.0f);
            addRoundedOutline(cx-260*scale,cy-125*scale,cx+260*scale,cy+25*scale,12*scale,0.30f,0.45f,0.48f,0.9f);
            drawStyledButton(TouchRect(cx-145*scale,cy+75*scale,cx+145*scale,cy+75*scale+bh),10*scale,scale,false,false);
        }
        flushGeometry();
        textRenderer.setViewport(viewportW, viewportH);
        textRenderer.begin();
        textRenderer.drawText("PARANORMAL",cx,cy-205*scale,1.75f*scale,0.91f,0.95f,0.96f,1.0f,TextAlign::Center,true);
        textRenderer.drawText("21ST STREET INVESTIGATION",cx,cy-165*scale,0.58f*scale,0.60f,0.75f,0.80f,1.0f,TextAlign::Center,true);
        if (screen == 0) {
            textRenderer.drawText("PLAY",cx,y1,0.95f*scale,1.0f,0.91f,0.78f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("SETTINGS",cx,y1+bh+gap,0.82f*scale,0.86f,0.93f,0.96f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("QUIT",cx,y1+bh*2+gap*2,0.82f*scale,0.86f,0.93f,0.96f,1.0f,TextAlign::Center,true);
        } else if (screen == 1) {
            textRenderer.drawText("SELECT LOCATION",cx,cy-135*scale,0.86f*scale,0.91f,0.95f,0.96f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("21ST STREET",cx,cy-55*scale,1.15f*scale,0.95f,0.86f,0.68f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("AVAILABLE  /  HAUNTED RESIDENCE",cx,cy-5*scale,0.52f*scale,0.55f,0.90f,0.68f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("PLAY",cx,cy+96*scale,0.82f*scale,1.0f,0.91f,0.78f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("BACK",cx,cy+176*scale,0.75f*scale,0.86f,0.93f,0.96f,1.0f,TextAlign::Center,true);
        } else {
            const char* q = preset==QualityPreset::Low?"LOW":(preset==QualityPreset::Medium?"MEDIUM":(preset==QualityPreset::High?"HIGH":"ULTRA"));
            textRenderer.drawText("GRAPHICAL SETTINGS",cx,cy-105*scale,0.92f*scale,0.95f,0.91f,0.82f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("GRAPHICS QUALITY",cx,cy-35*scale,0.68f*scale,0.72f,0.83f,0.87f,1.0f,TextAlign::Center,true);
            textRenderer.drawText(q,cx,cy+8*scale,1.0f*scale,0.45f,0.91f,0.72f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("TAP TO CYCLE QUALITY",cx,cy+48*scale,0.44f*scale,0.55f,0.68f,0.72f,1.0f,TextAlign::Center,true);
            textRenderer.drawText("BACK",cx,cy+106*scale,0.78f*scale,0.90f,0.94f,0.96f,1.0f,TextAlign::Center,true);
        }
        textRenderer.drawText("FIELD OPERATIONS  /  BUILD 01",cx,cy+220*scale,0.40f*scale,0.42f,0.55f,0.60f,0.9f,TextAlign::Center,true);
        textRenderer.end();
    }

    bool initialize() {
        const char* vs =
            "#version 300 es\n"
            "layout(location = 0) in vec2 aPosition;\n"
            "layout(location = 1) in vec4 aColor;\n"
            "uniform vec2 uViewportSize;\n"
            "out vec4 vColor;\n"
            "void main() {\n"
            "    float ndcX = (aPosition.x / uViewportSize.x) * 2.0 - 1.0;\n"
            "    float ndcY = 1.0 - (aPosition.y / uViewportSize.y) * 2.0;\n"
            "    vColor = aColor;\n"
            "    gl_Position = vec4(ndcX, ndcY, 0.0, 1.0);\n"
            "}\n";

        const char* fs =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec4 vColor;\n"
            "out vec4 fragColor;\n"
            "void main() {\n"
            "    fragColor = vColor;\n"
            "}\n";

        program = gles::createProgram(vs, fs, nullptr, 0, "UIRenderer_ES3");
        if (!program) return false;

        uViewportSizeLoc = glGetUniformLocation(program, "uViewportSize");

        vao = gles::createVertexArray();
        vboCapacityBytes = static_cast<GLsizeiptr>(4096 * sizeof(UIVertex));
        vbo = gles::createBuffer(GL_ARRAY_BUFFER, vboCapacityBytes, nullptr, GL_DYNAMIC_DRAW);
        if (!vao || !vbo) return false;

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UIVertex), reinterpret_cast<const void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(UIVertex), reinterpret_cast<const void*>(2 * sizeof(float)));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        triVertices.reserve(2048);
        lineVertices.reserve(1024);
        return true;
    }

    void render(
        const TouchInput& touch,
        const Interaction& interaction,
        const EMFReader& emf,
        const IRThermometer& irTherm,
        const UVFlashlight& uvFlashlight,
        const street21::InteractionTarget& worldTarget,
        const PauseSystem& pauseSystem,
        QualityPreset activePreset,
        const Mat4& viewProj,
        TextRenderer& textRenderer,
        const paranormal::GhostManager* ghostManager = nullptr,
        const paranormal::JournalUI* journal = nullptr,
        const paranormal::InvestigationManager* investigation = nullptr,
        bool dotsEquipped = false,
        bool dotsDeployed = false,
        bool dotsOn = false,
        bool dotsObserved = false,
        bool mainFlashlightOn = true
    ) {
        viewportW = touch.screenWidth > 1.0f ? touch.screenWidth : 1600.0f;
        viewportH = touch.screenHeight > 1.0f ? touch.screenHeight : 720.0f;
        responsiveLayout.update(viewportW, viewportH);
        const float uiScale = responsiveLayout.scale();

        triVertices.clear();
        lineVertices.clear();

        // Top-left equipment status HUD card
        const float pillX0 = 32.0f * uiScale;
        const float pillY0 = 24.0f * uiScale;
        const float pillX1 = 490.0f * uiScale;
        const float pillY1 = 112.0f * uiScale;
        const float pillRad = 14.0f * uiScale;

        bool hasWorldTarget = worldTarget.isValid();
        bool irEquipped = interaction.isIRThermometerEquipped();
        bool uvEquipped = interaction.isUVFlashlightEquipped();
        bool dotsSelected = dotsEquipped;

        const bool journalOpen = (journal != nullptr && journal->isOpen());
        if (pauseSystem.isGameplay() && !journalOpen) {
            // 1. Center Crosshair
            const float midX = viewportW * 0.5f;
            const float midY = viewportH * 0.5f;
            const float crossAlpha = hasWorldTarget ? 0.95f : 0.72f;
            const float crossR = irEquipped ? 1.00f : (hasWorldTarget ? 0.58f : 0.94f);
            const float crossG = irEquipped ? 0.55f : (hasWorldTarget ? 0.88f : 0.97f);
            const float crossB = irEquipped ? 0.25f : 1.00f;

            const float dotHalf = 1.8f * uiScale;
            const float innerGap = 6.0f * uiScale;
            const float outerLen = 13.0f * uiScale;

            addRect(midX - dotHalf, midY - dotHalf, midX + dotHalf, midY + dotHalf, crossR, crossG, crossB, crossAlpha);
            addLine(midX - outerLen, midY, midX - innerGap, midY, crossR, crossG, crossB, crossAlpha * 0.85f);
            addLine(midX + innerGap, midY, midX + outerLen, midY, crossR, crossG, crossB, crossAlpha * 0.85f);
            addLine(midX, midY - outerLen, midX, midY - innerGap, crossR, crossG, crossB, crossAlpha * 0.85f);
            addLine(midX, midY + innerGap, midX, midY + outerLen, crossR, crossG, crossB, crossAlpha * 0.85f);

            // 2. Virtual Joystick
            const float jx = touch.joystickX;
            const float jy = touch.joystickY;
            const float jr = touch.joystickRadius;

            addFilledCircle(jx, jy, jr, 56, 0.06f, 0.11f, 0.18f, touch.joystickActive ? 0.34f : 0.24f);
            addFilledCircle(jx, jy, jr * 0.62f, 48, 0.25f, 0.56f, 0.88f, 0.10f);
            addCircleOutline(jx, jy, jr, 56, 0.55f, 0.78f, 1.00f, touch.joystickActive ? 0.78f : 0.52f);
            addCircleOutline(jx, jy, jr * 0.62f, 48, 0.65f, 0.84f, 1.00f, 0.28f);

            const float kx = jx + touch.knobX;
            const float ky = jy + touch.knobY;
            const float kr = jr * 0.36f;

            addFilledCircle(kx, ky + 4.0f * uiScale, kr * 1.04f, 40, 0.02f, 0.05f, 0.10f, 0.35f);
            addFilledCircle(
                kx, ky, kr, 40,
                touch.joystickActive ? 0.72f : 0.62f,
                touch.joystickActive ? 0.87f : 0.81f,
                1.00f,
                touch.joystickActive ? 0.88f : 0.74f
            );
            addFilledCircle(kx, ky, kr * 0.68f, 32, 0.92f, 0.96f, 1.00f, 0.85f);
            addCircleOutline(kx, ky, kr, 40, 1.00f, 1.00f, 1.00f, 0.90f);

            // 3. Top-Left Equipment HUD Card & Top-Right PAUSE Button
            addRoundedPanel(pillX0, pillY0, pillX1, pillY1, pillRad, 0.03f, 0.08f, 0.14f, 0.68f);
            addRoundedOutline(
                pillX0, pillY0, pillX1, pillY1, pillRad,
                irEquipped ? 0.95f : 0.38f,
                irEquipped ? 0.54f : 0.70f,
                irEquipped ? 0.18f : 0.98f,
                0.65f
            );

            drawStyledButton(touch.pauseBtn, 14.0f * uiScale, uiScale, false, false, false);
            const bool favRoomVisible = (ghostManager != nullptr && ghostManager->isDebugOverlayVisible());
            drawStyledButton(touch.favouriteRoomBtn, 12.0f * uiScale, uiScale, favRoomVisible, false, favRoomVisible);

            // 4. Contextual World Interaction Button
            if (hasWorldTarget) {
                drawStyledButton(touch.interactBtn, 18.0f * uiScale, uiScale, true, touch.interactPressed, false);
            }

            // 5. IR Thermometer Measurement Trigger Button ([ SCAN ]) when IR Thermometer is active
            if (irEquipped || uvEquipped || dotsSelected) {
                drawStyledButton(touch.measureBtn, 18.0f * uiScale, uiScale,
                                 uvEquipped && uvFlashlight.isOn(), touch.measurePressed, uvEquipped);
            }
            drawStyledButton(touch.flashlightBtn, 14.0f * uiScale, uiScale, mainFlashlightOn, false, false);
            if (dotsSelected && dotsDeployed) {
                drawStyledButton(touch.dotsPickupBtn, 14.0f * uiScale, uiScale, false, false, true);
            }

            // 6. Bottom-Right Gadget Cycle Button ([ EMF ] <-> [ TEMP ])
            drawStyledButton(touch.actionBtn, 20.0f * uiScale, uiScale, true, touch.actionPressed, irEquipped);
        } else if (!journalOpen) {
            addRect(0.0f, 0.0f, viewportW, viewportH, 0.01f, 0.02f, 0.04f, 0.52f);

            if (pauseSystem.isPauseMenuOpen()) {
                float panelRad = 22.0f * uiScale;
                addRoundedPanel(
                    touch.pausePanel.x0 + 6.0f * uiScale, touch.pausePanel.y0 + 8.0f * uiScale,
                    touch.pausePanel.x1 + 6.0f * uiScale, touch.pausePanel.y1 + 8.0f * uiScale,
                    panelRad, 0.0f, 0.01f, 0.02f, 0.55f
                );
                addRoundedPanel(
                    touch.pausePanel.x0, touch.pausePanel.y0,
                    touch.pausePanel.x1, touch.pausePanel.y1,
                    panelRad, 0.03f, 0.07f, 0.12f, 0.88f
                );
                addRoundedOutline(
                    touch.pausePanel.x0, touch.pausePanel.y0,
                    touch.pausePanel.x1, touch.pausePanel.y1,
                    panelRad, 0.42f, 0.74f, 1.00f, 0.72f
                );

                drawStyledButton(touch.resumeBtn, 16.0f * uiScale, uiScale, true, touch.pressedMenuButtonId == 10, false);
                drawStyledButton(touch.settingsBtn, 16.0f * uiScale, uiScale, false, touch.pressedMenuButtonId == 11, false);
            } else if (pauseSystem.isSettingsMenuOpen()) {
                float panelRad = 22.0f * uiScale;
                addRoundedPanel(
                    touch.settingsPanel.x0 + 6.0f * uiScale, touch.settingsPanel.y0 + 8.0f * uiScale,
                    touch.settingsPanel.x1 + 6.0f * uiScale, touch.settingsPanel.y1 + 8.0f * uiScale,
                    panelRad, 0.0f, 0.01f, 0.02f, 0.55f
                );
                addRoundedPanel(
                    touch.settingsPanel.x0, touch.settingsPanel.y0,
                    touch.settingsPanel.x1, touch.settingsPanel.y1,
                    panelRad, 0.03f, 0.07f, 0.12f, 0.90f
                );
                addRoundedOutline(
                    touch.settingsPanel.x0, touch.settingsPanel.y0,
                    touch.settingsPanel.x1, touch.settingsPanel.y1,
                    panelRad, 0.42f, 0.74f, 1.00f, 0.75f
                );

                int activeIdx = static_cast<int>(activePreset);
                for (int i = 0; i < 4; ++i) {
                    drawStyledButton(
                        touch.presetBtns[i],
                        16.0f * uiScale,
                        uiScale,
                        i == activeIdx,
                        touch.pressedMenuButtonId == (20 + i),
                        false
                    );
                }

                drawStyledButton(touch.settingsBackBtn, 16.0f * uiScale, uiScale, false, touch.pressedMenuButtonId == 29, false);
            }
        }

        const bool showGhostDebug = (ghostManager != nullptr && ghostManager->isDebugOverlayVisible() && ghostManager->isActive() && !(journal != nullptr && journal->isOpen()));
        const float dbgW = 430.0f * uiScale;
        const float dbgH = 300.0f * uiScale;
        const float dbgX1 = viewportW - 36.0f * uiScale;
        const float dbgX0 = dbgX1 - dbgW;
        const float dbgY0 = touch.favouriteRoomBtn.y1 + 14.0f * uiScale;
        const float dbgY1 = dbgY0 + dbgH;

        if (showGhostDebug) {
            addRoundedPanel(dbgX0, dbgY0, dbgX1, dbgY1, 14.0f * uiScale, 0.02f, 0.05f, 0.09f, 0.80f);
            addRoundedOutline(dbgX0, dbgY0, dbgX1, dbgY1, 14.0f * uiScale, 0.96f, 0.56f, 0.22f, 0.78f);
        }

        // Journal control and redesigned full-screen notebook. When open, no gameplay HUD
        // geometry is emitted, so the journal is the only visible interactive layer.
        if (journal != nullptr && investigation != nullptr) {
            const float s=uiScale;
            if (!journal->isOpen() && pauseSystem.isGameplay()) {
                addRoundedPanel(520*s,24*s,690*s,78*s,13*s,0.10f,0.075f,0.045f,0.94f);
                addRoundedOutline(520*s,24*s,690*s,78*s,13*s,0.88f,0.72f,0.42f,1.0f);
            }
            if (journal->isOpen()) {
                const float lx=journal->left(),ty=journal->top(),rx=journal->right(),by=journal->bottom();
                addRect(0,0,viewportW,viewportH,0.006f,0.009f,0.014f,0.94f);
                addRoundedPanel(lx-7*s,ty-7*s,rx+7*s,by+7*s,22*s,0.02f,0.018f,0.014f,0.98f);
                addRoundedPanel(lx,ty,rx,by,18*s,0.73f,0.66f,0.49f,1.0f);
                addRoundedPanel(lx+10*s,ty+10*s,rx-10*s,by-10*s,13*s,0.88f,0.82f,0.68f,1.0f);
                addRoundedPanel(lx+10*s,ty+10*s,rx-10*s,ty+62*s,12*s,0.15f,0.12f,0.085f,1.0f);
                addRoundedOutline(lx,ty,rx,by,18*s,0.48f,0.35f,0.19f,1.0f);
                for(int i=0;i<5;++i){auto r=journal->tabButton(i);bool active=static_cast<int>(journal->getPage())==i;
                    addRoundedPanel(r.x0,r.y0,r.x1,r.y1,9*s,active?0.22f:0.27f,active?0.17f:0.21f,active?0.10f:0.14f,1.0f);
                    addRoundedOutline(r.x0,r.y0,r.x1,r.y1,9*s,active?0.88f:0.55f,active?0.69f:0.43f,active?0.34f:0.22f,1.0f);
                }
                auto cr=journal->closeButton();addRoundedPanel(cr.x0,cr.y0,cr.x1,cr.y1,9*s,0.42f,0.12f,0.09f,1.0f);addRoundedOutline(cr.x0,cr.y0,cr.x1,cr.y1,9*s,0.92f,0.53f,0.37f,1.0f);
                const auto& ident=investigation->getIdentification();
                if(journal->getPage()==paranormal::JournalPage::Overview){
                    for(int i=0;i<3;++i){float x=lx+(38+i*250)*s;addRoundedPanel(x,ty+154*s,x+226*s,ty+244*s,10*s,0.78f,0.71f,0.56f,0.96f);addRoundedOutline(x,ty+154*s,x+226*s,ty+244*s,10*s,0.58f,0.43f,0.25f,0.9f);}
                    addRoundedPanel(lx+38*s,ty+270*s,rx-38*s,by-34*s,10*s,0.82f,0.75f,0.60f,0.96f);
                } else if(journal->getPage()==paranormal::JournalPage::Evidence){
                    for(int i=0;i<static_cast<int>(paranormal::EvidenceKind::Count);++i){float y=ty+(150+i*60)*s;addRoundedPanel(lx+34*s,y,rx-34*s,y+52*s,8*s,0.79f,0.72f,0.57f,0.98f);addRoundedOutline(lx+34*s,y,rx-34*s,y+52*s,8*s,0.57f,0.43f,0.25f,0.9f);auto b=journal->evidenceButton(i);const auto& e=ident.get(static_cast<paranormal::EvidenceKind>(i));addRoundedPanel(b.x0,b.y0,b.x1,b.y1,8*s,e.state==paranormal::EvidenceState::Confirmed?0.16f:(e.state==paranormal::EvidenceState::RuledOut?0.40f:0.30f),e.state==paranormal::EvidenceState::Confirmed?0.30f:0.25f,e.state==paranormal::EvidenceState::Confirmed?0.17f:0.13f,1.0f);}
                } else if(journal->getPage()==paranormal::JournalPage::Behaviour){
                    addRoundedPanel(lx+34*s,ty+150*s,rx-34*s,by-34*s,10*s,0.80f,0.73f,0.58f,0.98f);
                } else if(journal->getPage()==paranormal::JournalPage::Database){
                    addRoundedPanel(lx+34*s,ty+150*s,rx-34*s,by-34*s,10*s,0.79f,0.72f,0.57f,0.98f);addRoundedOutline(lx+34*s,ty+150*s,rx-34*s,by-34*s,10*s,0.57f,0.43f,0.25f,0.9f);
                } else if(journal->getPage()==paranormal::JournalPage::Identify){
                    const auto* defs=paranormal::getGhostDefinitions();int visible=0;
                    for(int i=0;i<paranormal::getGhostDefinitionCount();++i)if(ident.isCandidate(defs[i])){auto b=journal->candidateButton(visible++);bool selected=ident.selection()==defs[i].type;addRoundedPanel(b.x0,b.y0,b.x1,b.y1,10*s,selected?0.48f:0.79f,selected?0.35f:0.72f,selected?0.17f:0.57f,1.0f);addRoundedOutline(b.x0,b.y0,b.x1,b.y1,10*s,selected?0.93f:0.57f,selected?0.72f:0.43f,selected?0.34f:0.25f,1.0f);}
                    if(!ident.isSubmitted()){auto b=journal->submitButton();addRoundedPanel(b.x0,b.y0,b.x1,b.y1,10*s,0.18f,0.31f,0.19f,1.0f);addRoundedOutline(b.x0,b.y0,b.x1,b.y1,10*s,0.57f,0.86f,0.52f,1.0f);}
                }
            }
        }

        flushGeometry();

        // Render Text Layer
        textRenderer.setViewport(viewportW, viewportH);
        textRenderer.begin();

        if (pauseSystem.isGameplay() && !(journal != nullptr && journal->isOpen())) {
            // Project 3D LCD display text ONLY for the currently equipped device
            if (interaction.isEMFEquipped()) {
                emf.renderDisplayText(viewProj, viewportW, viewportH, textRenderer);
            } else if (irEquipped) {
                irTherm.renderDisplayText(viewProj, viewportW, viewportH, textRenderer);
            }

            float tx = pillX0 + 18.0f * uiScale;
            textRenderer.drawText("21ST STREET", tx, pillY0 + 18.0f * uiScale, 0.58f * uiScale, 0.62f, 0.84f, 0.98f, 0.92f, TextAlign::Left, true);

            if (interaction.isEMFEquipped()) {
                textRenderer.drawText("DEVICE: EMF METER", tx, pillY0 + 48.0f * uiScale, 0.66f * uiScale, 0.90f, 0.96f, 1.00f, 0.98f, TextAlign::Left, true);
                char sigBuf[64];
                std::snprintf(
                    sigBuf,
                    sizeof(sigBuf),
                    "SIGNAL: %.1f MG [LVL %d]",
                    static_cast<double>(emf.getSensor().getReading()),
                    emf.getSensor().getLevel()
                );
                textRenderer.drawText(sigBuf, tx, pillY0 + 80.0f * uiScale, 0.64f * uiScale, 0.58f, 0.96f, 0.76f, 0.96f, TextAlign::Left, true);
            } else if (irEquipped) {
                textRenderer.drawText("DEVICE: IR THERMOMETER", tx, pillY0 + 48.0f * uiScale, 0.66f * uiScale, 1.00f, 0.82f, 0.58f, 0.98f, TextAlign::Left, true);
                char tempHudBuf[64];
                if (irTherm.getSensor().isReadingValid()) {
                    std::snprintf(
                        tempHudBuf,
                        sizeof(tempHudBuf),
                        "LAST READING: %.1f \xC2\xB0""C (%s)",
                        static_cast<double>(irTherm.getSensor().getTemperatureC()),
                        irTherm.getSensor().isHoldActive() ? "HOLD" : "SCAN"
                    );
                } else {
                    std::snprintf(tempHudBuf, sizeof(tempHudBuf), "LAST READING: ---- \xC2\xB0""C");
                }
                textRenderer.drawText(tempHudBuf, tx, pillY0 + 80.0f * uiScale, 0.62f * uiScale, 1.00f, 0.76f, 0.36f, 0.96f, TextAlign::Left, true);
            } else if (dotsSelected) {
                textRenderer.drawText("DEVICE: DOTS PROJECTOR", tx, pillY0 + 48.0f * uiScale, 0.66f * uiScale, 0.40f, 1.00f, 0.54f, 0.98f, TextAlign::Left, true);
                const char* dotsStatus = !dotsDeployed ? "STATUS: PACKED" : (dotsOn ? (dotsObserved ? "MANIFESTATION OBSERVED" : "PROJECTING GREEN DOTS") : "STATUS: POWER OFF");
                textRenderer.drawText(dotsStatus, tx, pillY0 + 80.0f * uiScale, 0.58f * uiScale, 0.40f, 1.00f, 0.54f, 0.98f, TextAlign::Left, true);
            } else {
                textRenderer.drawText("DEVICE: UV FLASHLIGHT", tx, pillY0 + 48.0f * uiScale, 0.66f * uiScale, 0.78f, 0.55f, 1.00f, 0.98f, TextAlign::Left, true);
                char uvBuf[64];
                std::snprintf(uvBuf, sizeof(uvBuf), "UV TRACES: %d/3%s",
                              uvFlashlight.getDiscoveredCount(),
                              uvFlashlight.isEvidenceVisible() ? "  TRACE IN VIEW" : "");
                textRenderer.drawText(uvBuf, tx, pillY0 + 80.0f * uiScale, 0.62f * uiScale, 0.78f, 0.62f, 1.00f, 0.98f, TextAlign::Left, true);
            }

            if (uvEquipped) {
                if (uvFlashlight.isEvidenceVisible()) {
                    const float cx = viewportW * 0.5f, cy = viewportH * 0.5f;
                    addRoundedPanel(cx - 170.0f*uiScale, cy + 42.0f*uiScale, cx + 170.0f*uiScale, cy + 94.0f*uiScale, 10.0f*uiScale, 0.12f, 0.04f, 0.28f, 0.88f);
                    addRoundedOutline(cx - 170.0f*uiScale, cy + 42.0f*uiScale, cx + 170.0f*uiScale, cy + 94.0f*uiScale, 10.0f*uiScale, 0.70f, 0.42f, 1.00f, 0.95f);
                }
            }

            float pCenterX = (touch.pauseBtn.x0 + touch.pauseBtn.x1) * 0.5f;
            float pCenterY = (touch.pauseBtn.y0 + touch.pauseBtn.y1) * 0.5f;
            textRenderer.drawText("PAUSE", pCenterX, pCenterY, 0.78f * uiScale, 0.92f, 0.97f, 1.00f, 0.96f, TextAlign::Center, true);

            float favCenterX = (touch.favouriteRoomBtn.x0 + touch.favouriteRoomBtn.x1) * 0.5f;
            float favCenterY = (touch.favouriteRoomBtn.y0 + touch.favouriteRoomBtn.y1) * 0.5f;
            const char* favLabel = (ghostManager != nullptr && ghostManager->isDebugOverlayVisible()) ? "HIDE ROOM" : "FAV ROOM";
            textRenderer.drawText(favLabel, favCenterX, favCenterY, 0.72f * uiScale, 1.00f, 0.91f, 0.68f, 1.00f, TextAlign::Center, true);

            if (hasWorldTarget) {
                float iCenterX = (touch.interactBtn.x0 + touch.interactBtn.x1) * 0.5f;
                float iCenterY = (touch.interactBtn.y0 + touch.interactBtn.y1) * 0.5f;
                float iScale = (worldTarget.prompt.size() > 16 ? 0.64f : 0.78f) * uiScale;
                textRenderer.drawText(worldTarget.prompt.c_str(), iCenterX, iCenterY, iScale, 0.95f, 0.99f, 1.00f, 1.00f, TextAlign::Center, true);
            }

            float flashlightCenterX=(touch.flashlightBtn.x0+touch.flashlightBtn.x1)*0.5f;
            float flashlightCenterY=(touch.flashlightBtn.y0+touch.flashlightBtn.y1)*0.5f;
            textRenderer.drawText(mainFlashlightOn ? "FLASHLIGHT ON" : "FLASHLIGHT OFF", flashlightCenterX, flashlightCenterY,
                0.68f * uiScale, mainFlashlightOn ? 1.00f : 0.72f, mainFlashlightOn ? 0.91f : 0.78f,
                mainFlashlightOn ? 0.68f : 0.82f, 1.00f, TextAlign::Center, true);

            if (irEquipped || uvEquipped || dotsSelected) {
                float mCenterX = (touch.measureBtn.x0 + touch.measureBtn.x1) * 0.5f;
                float mCenterY = (touch.measureBtn.y0 + touch.measureBtn.y1) * 0.5f;
                if (uvEquipped) {
                    textRenderer.drawText(uvFlashlight.isOn() ? "UV ON" : "UV OFF", mCenterX, mCenterY,
                        0.96f * uiScale, 0.84f, 0.68f, 1.00f, 1.00f, TextAlign::Center, true);
                } else if (dotsSelected) {
                    const float actionCenterX=dotsDeployed ? ((touch.measureBtn.x0+touch.measureBtn.x1)*0.5f+touch.measureBtn.x1)*0.5f : mCenterX;
                    textRenderer.drawText(dotsDeployed ? (dotsOn ? "POWER OFF" : "POWER ON") : "PLACE DOTS", actionCenterX, mCenterY,
                        0.72f * uiScale, 0.40f, 1.00f, 0.54f, 1.00f, TextAlign::Center, true);
                    if (dotsDeployed) {
                        float pickupX=(touch.dotsPickupBtn.x0+touch.dotsPickupBtn.x1)*0.5f;
                        textRenderer.drawText("PICK UP", pickupX, mCenterY, 0.68f*uiScale, 1.00f,0.78f,0.42f,1.0f,TextAlign::Center,true);
                    }
                } else {
                    textRenderer.drawText("SCAN", mCenterX, mCenterY, 0.96f * uiScale, 1.00f, 0.92f, 0.80f, 1.00f, TextAlign::Center, true);
                }
            }

            float btnCenterX = (touch.actionBtn.x0 + touch.actionBtn.x1) * 0.5f;
            float btnCenterY = (touch.actionBtn.y0 + touch.actionBtn.y1) * 0.5f;
            const char* btnLabel = irEquipped ? "TEMP" : (uvEquipped ? "UV" : (dotsSelected ? "DOTS" : "EMF"));
            textRenderer.drawText(btnLabel, btnCenterX, btnCenterY - 8.0f * uiScale, 0.98f * uiScale, 0.96f, 0.99f, 1.00f, 1.00f, TextAlign::Center, true);
            textRenderer.drawText("NEXT GADGET", btnCenterX, btnCenterY + 20.0f * uiScale, 0.46f * uiScale, 0.78f, 0.90f, 1.00f, 0.86f, TextAlign::Center, true);
            if (uvEquipped && uvFlashlight.isEvidenceVisible()) {
                textRenderer.drawText("UV FINGERPRINT DETECTED", viewportW * 0.5f, viewportH * 0.5f + 68.0f * uiScale, 0.72f * uiScale, 0.82f, 0.64f, 1.00f, 1.00f, TextAlign::Center, true);
                char distBuf[48];
                std::snprintf(distBuf, sizeof(distBuf), "DISTANCE: %.1f M", static_cast<double>(uvFlashlight.getEvidenceDistance()));
                textRenderer.drawText(distBuf, viewportW * 0.5f, viewportH * 0.5f + 88.0f * uiScale, 0.52f * uiScale, 0.72f, 0.58f, 0.94f, 0.96f, TextAlign::Center, true);
            }
        } else if (pauseSystem.isPauseMenuOpen()) {
            float midX = viewportW * 0.5f;
            textRenderer.drawText("PAUSED", midX, touch.pausePanel.y0 + 48.0f * uiScale, 1.25f * uiScale, 0.92f, 0.97f, 1.00f, 0.98f, TextAlign::Center, true);
            textRenderer.drawText("21ST STREET INVESTIGATION", midX, touch.pausePanel.y0 + 86.0f * uiScale, 0.62f * uiScale, 0.58f, 0.82f, 0.98f, 0.85f, TextAlign::Center, true);

            float rCenterY = (touch.resumeBtn.y0 + touch.resumeBtn.y1) * 0.5f;
            float sCenterY = (touch.settingsBtn.y0 + touch.settingsBtn.y1) * 0.5f;
            textRenderer.drawText("RESUME", midX, rCenterY, 0.98f * uiScale, 0.96f, 0.99f, 1.00f, 1.00f, TextAlign::Center, true);
            textRenderer.drawText("SETTINGS", midX, sCenterY, 0.95f * uiScale, 0.86f, 0.94f, 1.00f, 0.96f, TextAlign::Center, true);
        } else if (pauseSystem.isSettingsMenuOpen()) {
            float midX = viewportW * 0.5f;
            textRenderer.drawText("GRAPHICS SETTINGS", midX, touch.settingsPanel.y0 + 48.0f * uiScale, 1.18f * uiScale, 0.92f, 0.97f, 1.00f, 0.98f, TextAlign::Center, true);

            const char* presetNames[4] = {"LOW", "MEDIUM", "HIGH", "ULTRA"};
            int activeIdx = static_cast<int>(activePreset);

            char activeSub[64];
            std::snprintf(activeSub, sizeof(activeSub), "ACTIVE PRESET: %s", presetNames[activeIdx]);
            textRenderer.drawText(activeSub, midX, touch.settingsPanel.y0 + 88.0f * uiScale, 0.66f * uiScale, 0.56f, 0.92f, 0.82f, 0.95f, TextAlign::Center, true);

            for (int i = 0; i < 4; ++i) {
                float cx = (touch.presetBtns[i].x0 + touch.presetBtns[i].x1) * 0.5f;
                float cy = (touch.presetBtns[i].y0 + touch.presetBtns[i].y1) * 0.5f;
                bool isSel = (i == activeIdx);
                textRenderer.drawText(
                    presetNames[i],
                    cx,
                    isSel ? (cy - 10.0f * uiScale) : cy,
                    0.90f * uiScale,
                    isSel ? 0.62f : 0.88f,
                    isSel ? 0.98f : 0.94f,
                    isSel ? 0.84f : 1.00f,
                    1.00f,
                    TextAlign::Center,
                    true
                );
                if (isSel) {
                    textRenderer.drawText("ACTIVE", cx, cy + 18.0f * uiScale, 0.54f * uiScale, 0.62f, 0.98f, 0.84f, 0.95f, TextAlign::Center, true);
                }
            }

            float bCenterY = (touch.settingsBackBtn.y0 + touch.settingsBackBtn.y1) * 0.5f;
            textRenderer.drawText("BACK", midX, bCenterY, 0.92f * uiScale, 0.92f, 0.97f, 1.00f, 0.98f, TextAlign::Center, true);
        }

        if (showGhostDebug) {
            const paranormal::ActiveGhostEntity& ag = ghostManager->getActiveGhost();
            const paranormal::GhostActivityState st = ghostManager->getScheduler().getState();
            const float emfOut = ghostManager->getEMFActivity().getCurrentEffectiveIntensity();
            const float tempOff = ghostManager->getTemperatureActivity().getMaximumRoomTemperatureOffsetC();

            float dx = dbgX0 + 16.0f * uiScale;
            float dy = dbgY0 + 16.0f * uiScale;
            float lineStep = 26.0f * uiScale;
            float dScale = 0.54f * uiScale;

            char lineBuf[96];
            textRenderer.drawText("[DEV] GHOST ENTITY DEBUG (F3)", dx, dy, dScale * 1.04f, 1.00f, 0.72f, 0.34f, 0.98f, TextAlign::Left, true);
            dy += lineStep * 1.15f;

            std::snprintf(lineBuf, sizeof(lineBuf), "GHOST TYPE: %s", paranormal::ghostTypeToString(ag.profile.type));
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.92f, 0.97f, 1.00f, 0.96f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "GHOST POWER: %.2f", static_cast<double>(ag.profile.ghostPower));
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.92f, 0.97f, 1.00f, 0.96f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "FAVOURITE LOCATION: %s", ag.assignedRoomName.c_str());
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.62f, 0.96f, 0.82f, 0.96f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "SPAWNABLE FAVOURITE ROOMS: %d / 7", ag.spawnableRoomCount);
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.62f, 0.96f, 0.82f, 0.96f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "HOTSPOT: (%.1f, %.1f, %.1f)",
                          static_cast<double>(ag.favouriteLocationPosition.x),
                          static_cast<double>(ag.favouriteLocationPosition.y),
                          static_cast<double>(ag.favouriteLocationPosition.z));
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.84f, 0.92f, 1.00f, 0.94f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "GHOST POSITION: (%.1f, %.1f, %.1f)%s",
                          static_cast<double>(ag.physicalPosition.x),
                          static_cast<double>(ag.physicalPosition.y),
                          static_cast<double>(ag.physicalPosition.z),
                          ag.wandering ? " [WANDERING]" : " [STATIONARY]");
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.92f, 0.82f, 0.64f, 0.94f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "ACTIVITY STATE: %s", paranormal::ghostActivityStateToString(st));
            textRenderer.drawText(lineBuf, dx, dy, dScale, 1.00f, 0.84f, 0.44f, 0.96f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "EMF INTENSITY: %.2f MG (R=%.1fM)",
                          static_cast<double>(emfOut),
                          static_cast<double>(ag.profile.emfDetectionRadius));
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.58f, 0.96f, 0.76f, 0.96f, TextAlign::Left, true);
            dy += lineStep;

            std::snprintf(lineBuf, sizeof(lineBuf), "TEMP OFFSET: %+.1f C", static_cast<double>(tempOff));
            textRenderer.drawText(lineBuf, dx, dy, dScale, 0.52f, 0.90f, 1.00f, 0.96f, TextAlign::Left, true);
            dy += lineStep;

            textRenderer.drawText("TEMPERATURE MODEL: ROOM-WIDE", dx, dy, dScale, 0.52f, 0.90f, 1.00f, 0.96f, TextAlign::Left, true);
        }

        if (journal != nullptr && investigation != nullptr) {
            const float s=uiScale;
            if (!journal->isOpen() && pauseSystem.isGameplay()) {
                textRenderer.drawText("FIELD JOURNAL",605*s,51*s,0.72f*s,0.98f,0.88f,0.66f,1.0f,TextAlign::Center,true);
            } else if (journal->isOpen()) {
                const float lx=journal->left(),ty=journal->top(),rx=journal->right(),by=journal->bottom();
                const auto& ident=investigation->getIdentification();
                textRenderer.drawText("FIELD JOURNAL",lx+32*s,ty+38*s,1.02f*s,0.94f,0.84f,0.62f,1.0f,TextAlign::Left,true);
                textRenderer.drawText("21ST STREET  /  CASE FILE 001",rx-102*s,ty+37*s,0.48f*s,0.78f,0.68f,0.48f,1.0f,TextAlign::Right,true);
                textRenderer.drawText("X",(journal->closeButton().x0+journal->closeButton().x1)*0.5f,(journal->closeButton().y0+journal->closeButton().y1)*0.5f,0.90f*s,1.0f,0.91f,0.84f,1.0f,TextAlign::Center,true);
                const char* tabs[5]={"CASE","EVIDENCE","LOG","GHOSTS","IDENTIFY"};
                for(int i=0;i<5;++i){auto b=journal->tabButton(i);textRenderer.drawText(tabs[i],(b.x0+b.x1)*0.5f,(b.y0+b.y1)*0.5f,0.54f*s,0.98f,0.87f,0.65f,1.0f,TextAlign::Center,true);}
                float x=lx+46*s,y=ty+150*s,line=30*s;
                if(journal->getPage()==paranormal::JournalPage::Overview){
                    textRenderer.drawText("INVESTIGATION OVERVIEW",x,y,0.76f*s,0.24f,0.17f,0.10f,1.0f);y+=line;
                    char t[32],buf[160];paranormal::formatInvestigationTime(investigation->time(),t,sizeof(t));
                    const char* labels[3]={"ELAPSED TIME","EVIDENCE FOUND","GHOST CANDIDATES"};
                    std::snprintf(buf,sizeof(buf),"%s",t);textRenderer.drawText(labels[0],lx+54*s,ty+177*s,0.46f*s,0.40f,0.30f,0.19f,1.0f);textRenderer.drawText(buf,lx+54*s,ty+215*s,0.78f*s,0.18f,0.13f,0.07f,1.0f);
                    std::snprintf(buf,sizeof(buf),"%d / %d",ident.confirmedCount(),static_cast<int>(paranormal::EvidenceKind::Count));textRenderer.drawText(labels[1],lx+304*s,ty+177*s,0.46f*s,0.40f,0.30f,0.19f,1.0f);textRenderer.drawText(buf,lx+304*s,ty+215*s,0.78f*s,0.18f,0.13f,0.07f,1.0f);
                    std::snprintf(buf,sizeof(buf),"%d",ident.candidateCount(paranormal::getGhostDefinitions(),paranormal::getGhostDefinitionCount()));textRenderer.drawText(labels[2],lx+554*s,ty+177*s,0.46f*s,0.40f,0.30f,0.19f,1.0f);textRenderer.drawText(buf,lx+554*s,ty+215*s,0.78f*s,0.18f,0.13f,0.07f,1.0f);
                    y=ty+292*s;textRenderer.drawText("LOCATION  21ST STREET - HAUNTED HOUSE",x,y,0.66f*s,0.20f,0.14f,0.08f,1.0f);y+=line;
                    if(ghostManager&&ghostManager->isActive()){const auto& g=ghostManager->getActiveGhost();std::snprintf(buf,sizeof(buf),"FAVOURITE ROOM  %s",g.assignedRoomName.c_str());textRenderer.drawText(buf,x,y,0.62f*s,0.20f,0.14f,0.08f,1.0f);y+=line;const char* current="UNKNOWN";const auto& rooms=ghostManager->getRoomRegistry().getRooms();for(const auto& r:rooms)if(g.physicalPosition.x>=r.minX&&g.physicalPosition.x<=r.maxX&&g.physicalPosition.z>=r.minZ&&g.physicalPosition.z<=r.maxZ){current=r.name.c_str();break;}std::snprintf(buf,sizeof(buf),"LAST KNOWN GHOST AREA  %s",current);textRenderer.drawText(buf,x,y,0.62f*s,0.20f,0.14f,0.08f,1.0f);y+=line;std::snprintf(buf,sizeof(buf),"ACTIVITY  %s",paranormal::ghostActivityStateToString(ghostManager->getScheduler().getState()));textRenderer.drawText(buf,x,y,0.62f*s,0.20f,0.14f,0.08f,1.0f);}
                    textRenderer.drawText("The journal records observed clues only. Favourite room is not the ghost's permanent location.",x,by-58*s,0.50f*s,0.36f,0.27f,0.17f,1.0f);
                } else if(journal->getPage()==paranormal::JournalPage::Evidence){
                    textRenderer.drawText("EVIDENCE REGISTER",x,y,0.72f*s,0.24f,0.17f,0.10f,1.0f);y+=line;
                    for(int i=0;i<static_cast<int>(paranormal::EvidenceKind::Count);++i){auto k=static_cast<paranormal::EvidenceKind>(i);const auto& r=ident.get(k);auto b=journal->evidenceButton(i);const char* state=r.state==paranormal::EvidenceState::Confirmed?"CONFIRMED":(r.state==paranormal::EvidenceState::RuledOut?"RULED OUT":"UNKNOWN");const char* action=r.automatic?"LOCKED":"TAP TO CYCLE";textRenderer.drawText(paranormal::GhostIdentification::evidenceName(k),lx+58*s,b.y0+24*s,0.62f*s,0.20f,0.14f,0.08f,1.0f);textRenderer.drawText(state,(b.x0+b.x1)*0.5f,(b.y0+b.y1)*0.5f,0.48f*s,1.0f,0.91f,0.78f,1.0f,TextAlign::Center,true);textRenderer.drawText(action,lx+340*s,b.y0+24*s,0.44f*s,0.36f,0.27f,0.17f,1.0f);if(r.state==paranormal::EvidenceState::Confirmed&&r.automatic){char ts[24],detail[128];paranormal::formatInvestigationTime(r.timeSeconds,ts,sizeof(ts));std::snprintf(detail,sizeof(detail),"%s  |  %s",ts,r.source.c_str());textRenderer.drawText(detail,lx+340*s,b.y0+48*s,0.38f*s,0.36f,0.27f,0.17f,1.0f);}}
                    textRenderer.drawText("Tap CHANGE to cycle manual notes. AUTO evidence is locked.",x,by-44*s,0.48f*s,0.36f,0.27f,0.17f,1.0f);
                } else if(journal->getPage()==paranormal::JournalPage::Behaviour){
                    textRenderer.drawText("OBSERVATION TIMELINE",x,y,0.72f*s,0.24f,0.17f,0.10f,1.0f);y+=line;
                    const auto& entries=investigation->getLog().getEntries();int start=entries.size()>12?static_cast<int>(entries.size())-12:0;
                    if(entries.empty())textRenderer.drawText("No observations recorded yet.",x,y,0.62f*s,0.20f,0.14f,0.08f,1.0f);
                    for(int i=start;i<static_cast<int>(entries.size())&&i<start+12;++i){char ts[24],buf[220];paranormal::formatInvestigationTime(entries[i].timeSeconds,ts,sizeof(ts));std::snprintf(buf,sizeof(buf),"%s   [%s]   %s",ts,entries[i].category.c_str(),entries[i].message.c_str());textRenderer.drawText(buf,x,y,0.48f*s,0.20f,0.14f,0.08f,1.0f);y+=25*s;}
                } else if(journal->getPage()==paranormal::JournalPage::Database){
                    textRenderer.drawText("GHOST FIELD GUIDE",x,y,0.72f*s,0.24f,0.17f,0.10f,1.0f);y+=line;
                    const auto* defs=paranormal::getGhostDefinitions();for(int i=0;i<paranormal::getGhostDefinitionCount();++i){
                        textRenderer.drawText(defs[i].name,x,y,0.48f*s,0.20f,0.14f,0.08f,1.0f);y+=14*s;
                        textRenderer.drawText(defs[i].description,x+12*s,y,0.34f*s,0.28f,0.20f,0.12f,1.0f);y+=14*s;
                        textRenderer.drawText(defs[i].strengths,x+12*s,y,0.32f*s,0.34f,0.25f,0.15f,1.0f);y+=14*s;
                        char evidenceBuf[160]="EVIDENCE: ";
                        for(size_t e=0;e<defs[i].evidence.size();++e){
                            if(e>0)std::strncat(evidenceBuf,", ",sizeof(evidenceBuf)-std::strlen(evidenceBuf)-1);
                            std::strncat(evidenceBuf,paranormal::GhostIdentification::evidenceName(defs[i].evidence[e]),sizeof(evidenceBuf)-std::strlen(evidenceBuf)-1);
                        }
                        textRenderer.drawText(evidenceBuf,x+12*s,y,0.30f*s,0.40f,0.32f,0.18f,1.0f);y+=16*s;
                    }
                    textRenderer.drawText("UV traces are non-discriminating in this build.",x,by-42*s,0.46f*s,0.36f,0.27f,0.17f,1.0f);
                } else {
                    textRenderer.drawText("IDENTIFY THE ENTITY",x,y,0.72f*s,0.24f,0.17f,0.10f,1.0f);y+=line;
                    char count[80];std::snprintf(count,sizeof(count),"REMAINING CANDIDATES  %d",ident.candidateCount(paranormal::getGhostDefinitions(),paranormal::getGhostDefinitionCount()));textRenderer.drawText(count,x,y,0.54f*s,0.28f,0.20f,0.12f,1.0f);y+=24*s;
                    const auto* defs=paranormal::getGhostDefinitions();int visible=0;for(int i=0;i<paranormal::getGhostDefinitionCount();++i)if(ident.isCandidate(defs[i])){auto b=journal->candidateButton(visible++);const bool sel=ident.selection()==defs[i].type;textRenderer.drawText(defs[i].name,b.x0+18*s,b.y0+28*s,0.66f*s,0.18f,0.13f,0.07f,1.0f);textRenderer.drawText(sel?"SELECTED":"SELECT",b.x1-62*s,b.y0+28*s,0.48f*s,0.95f,0.85f,0.65f,1.0f,TextAlign::Center,true);}
                    if(visible==0)textRenderer.drawText("No candidates match the selected evidence. Review manual evidence notes.",x,y+30*s,0.50f*s,0.55f,0.20f,0.12f,1.0f);
                    if(ident.isSubmitted())textRenderer.drawText(ident.wasCorrect()?"CASE CLOSED - CORRECT IDENTIFICATION":"CASE CLOSED - INCORRECT IDENTIFICATION",x,by-42*s,0.58f*s,ident.wasCorrect()?0.08f:0.60f,ident.wasCorrect()?0.34f:0.13f,0.08f,1.0f);
                    else {auto b=journal->submitButton();textRenderer.drawText("SUBMIT CASE",(b.x0+b.x1)*0.5f,(b.y0+b.y1)*0.5f,0.58f*s,0.96f,0.95f,0.86f,1.0f,TextAlign::Center,true);}
                }
                textRenderer.drawText("CLOSE",(journal->closeButton().x0+journal->closeButton().x1)*0.5f,journal->closeButton().y1+15*s,0.36f*s,1.0f,0.88f,0.78f,1.0f,TextAlign::Center,true);
            }
        }

        textRenderer.end();

        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }

    void shutdown() {
        triVertices.clear();
        lineVertices.clear();
        gles::deleteVertexArray(vao);
        gles::deleteBuffer(vbo);
        gles::deleteProgram(program);
        vboCapacityBytes = 0;
    }
};

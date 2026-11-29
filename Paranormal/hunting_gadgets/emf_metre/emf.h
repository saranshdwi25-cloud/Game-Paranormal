#pragma once
#include <GLES3/gl3.h>
#include <cstdio>
#include <cmath>

#include "../../graphics/math3d.h"
#include "../../graphics/lighting.h"
#include "../../graphics/text_renderer.h"
#include "../../player/controller.h"

#include "emf_sensor.h"
#include "emf_material.h"
#include "emf_body.h"

// Main EMF Reader controller:
// - Manages equip/unequip animation and smooth first-person handheld sway/bob
// - Samples electromagnetic field via IParanormalSignalProvider (test source or future ghost AI)
// - Renders the 3D EMF mesh, emissive LEDs, additive glow halos, and live LCD screen readout
class EMFReader {
private:
    EMFMaterialLibrary materials;
    EMFBodyMesh bodyMesh;
    EMFSensor sensor;
    ParanormalSignalSource defaultTestSource;
    const IParanormalSignalProvider* activeProvider = nullptr;

    bool initialized = false;
    bool equipped = true;
    float equipBlend = 1.0f; // 0.0 = holstered/lowered, 1.0 = raised in hand

    // Smooth handheld motion & walking bob state
    float bobPhase = 0.0f;
    float idlePhase = 0.0f;
    float moveIntensity = 0.0f;
    float smoothedYaw = 0.0f;
    float smoothedPitch = 0.0f;
    float yawLag = 0.0f;
    float pitchLag = 0.0f;

    Mat4 lastModelMatrix = Mat4::identity();

    // Projects a local point on the EMF front screen into 2D screen pixel coordinates
    static bool projectLocalToScreen(
        const Vec3& localPt,
        const Mat4& model,
        const Mat4& viewProj,
        float viewportW,
        float viewportH,
        Vec2& outScreen
    ) {
        // Transform local -> world
        float wx = model.m[0] * localPt.x + model.m[4] * localPt.y + model.m[8]  * localPt.z + model.m[12];
        float wy = model.m[1] * localPt.x + model.m[5] * localPt.y + model.m[9]  * localPt.z + model.m[13];
        float wz = model.m[2] * localPt.x + model.m[6] * localPt.y + model.m[10] * localPt.z + model.m[14];

        // Transform world -> clip
        float cx = viewProj.m[0] * wx + viewProj.m[4] * wy + viewProj.m[8]  * wz + viewProj.m[12];
        float cy = viewProj.m[1] * wx + viewProj.m[5] * wy + viewProj.m[9]  * wz + viewProj.m[13];
        float cw = viewProj.m[3] * wx + viewProj.m[7] * wy + viewProj.m[11] * wz + viewProj.m[15];

        if (cw <= 0.0001f) return false;

        float ndcX = cx / cw;
        float ndcY = cy / cw;

        outScreen.x = (ndcX * 0.5f + 0.5f) * viewportW;
        outScreen.y = (0.5f - ndcY * 0.5f) * viewportH;
        return true;
    }

public:
    bool initialize() {
        if (initialized) return true;
        if (!materials.initialize()) return false;
        if (!bodyMesh.initialize()) {
            materials.shutdown();
            return false;
        }

        sensor.reset();
        equipped = true;
        equipBlend = 1.0f;

        // Fallback debug test emitter disabled by default; active GhostManager binds via setSignalProvider().
        defaultTestSource.position = Vec3(0.0f, 1.2f, 2.2f);
        defaultTestSource.configureProfile(GhostStrengthProfile::Medium);
        defaultTestSource.enabled = false;
        activeProvider = &defaultTestSource;

        initialized = true;
        return true;
    }

    void setEquipped(bool shouldEquip) {
        equipped = shouldEquip;
    }

    void toggleEquip() {
        equipped = !equipped;
    }

    bool isEquipped() const {
        return equipped;
    }

    bool isVisible() const {
        return equipBlend > 0.01f;
    }

    void setSignalProvider(const IParanormalSignalProvider* provider) {
        activeProvider = provider ? provider : &defaultTestSource;
    }

    void setDebugTestEmitterEnabled(bool enabled) {
        defaultTestSource.enabled = enabled;
        if (enabled) {
            activeProvider = &defaultTestSource;
        }
    }

    bool isDebugTestEmitterEnabled() const {
        return defaultTestSource.enabled && activeProvider == &defaultTestSource;
    }

    void setTestGhostProfile(GhostStrengthProfile profile) {
        defaultTestSource.configureProfile(profile);
    }

    void setTestFieldStrength(float strength) {
        sensor.setFieldStrength(strength);
    }

    ParanormalSignalSource& getTestFieldSource() {
        return defaultTestSource;
    }

    const EMFSensor& getSensor() const {
        return sensor;
    }

    void update(float dt, const FirstPersonController& player) {
        if (!initialized || dt <= 0.0f) return;

        // Smooth equip/unequip transition
        float targetBlend = equipped ? 1.0f : 0.0f;
        float equipRate = 7.5f;
        equipBlend += (targetBlend - equipBlend) * (1.0f - std::exp(-equipRate * dt));
        if (std::fabs(targetBlend - equipBlend) < 0.002f) {
            equipBlend = targetBlend;
        }

        // Update fallback debug source only if active, then sample activeProvider
        if (defaultTestSource.enabled && activeProvider == &defaultTestSource) {
            defaultTestSource.update(dt);
        }
        if (equipped) {
            Vec3 probePos = player.eye() + player.forward() * 0.45f;
            sensor.sampleFromProvider(activeProvider, probePos);
        } else {
            sensor.setFieldStrength(0.0f, 0.0f);
        }
        sensor.update(dt);

        // First-person walking bob & subtle breathing sway
        float speedMag = std::sqrt(player.moveX * player.moveX + player.moveY * player.moveY);
        speedMag = clampf(speedMag, 0.0f, 1.0f);
        moveIntensity += (speedMag - moveIntensity) * (1.0f - std::exp(-8.0f * dt));

        idlePhase += dt * 1.85f;
        if (idlePhase > 6.28318530718f) idlePhase -= 6.28318530718f;

        bobPhase += dt * (4.0f + 6.5f * moveIntensity);
        if (bobPhase > 6.28318530718f) bobPhase -= 6.28318530718f;

        // Subtle angular inertia lag when turning camera (clamped to prevent extreme jitter)
        float rawYawDelta = player.yaw - smoothedYaw;
        float rawPitchDelta = player.pitch - smoothedPitch;
        smoothedYaw = player.yaw;
        smoothedPitch = player.pitch;

        yawLag = clampf(yawLag + rawYawDelta * 0.35f, -0.09f, 0.09f);
        pitchLag = clampf(pitchLag + rawPitchDelta * 0.35f, -0.07f, 0.07f);

        float lagDecay = std::exp(-11.0f * dt);
        yawLag *= lagDecay;
        pitchLag *= lagDecay;
    }

    // Renders the 3D EMF device in first-person handheld view (UNCHANGED VISUALS)
    void render(
        const FirstPersonController& player,
        const Mat4& viewProj,
        const LightingSystem& lighting,
        float aspect
    ) {
        if (!initialized || !isVisible()) return;

        // Clear depth buffer so first-person handheld gadget never clips into world floor/walls
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        Vec3 camPos = player.eye();
        Vec3 camFwd = player.forward();
        Vec3 camRight = player.right();
        Vec3 camUp = player.up();

        // Smooth cubic ease for equip/unequip vertical raise
        float t = equipBlend;
        float ease = t * t * (3.0f - 2.0f * t);
        float holsterDrop = (1.0f - ease) * 0.32f;

        // Walking bob + breathing idle offset
        float walkBobX = std::cos(bobPhase * 0.5f) * 0.0085f * moveIntensity;
        float walkBobY = std::fabs(std::sin(bobPhase)) * 0.0095f * moveIntensity;
        float idleSwayX = std::sin(idlePhase) * 0.0020f;
        float idleSwayY = std::cos(idlePhase * 0.8f) * 0.0024f;

        // Keep device comfortably framed in lower-right foreground across aspect ratios
        float aspectFactor = clampf(aspect / (1600.0f / 720.0f), 0.72f, 1.15f);
        float rightOffset = 0.165f * aspectFactor + walkBobX + idleSwayX;
        float downOffset  = 0.105f + holsterDrop - walkBobY + idleSwayY;
        float fwdOffset   = 0.365f;

        Vec3 devicePos =
            camPos +
            camFwd * fwdOffset +
            camRight * rightOffset -
            camUp * downOffset;

        // Build exact camera-aligned rotation basis so the held device rotates seamlessly
        // with both yaw (horizontal) and pitch (vertical) camera movement.
        Mat4 camAlign = Mat4::identity();
        camAlign.m[0] = camRight.x; camAlign.m[4] = camUp.x; camAlign.m[8]  = -camFwd.x;
        camAlign.m[1] = camRight.y; camAlign.m[5] = camUp.y; camAlign.m[9]  = -camFwd.y;
        camAlign.m[2] = camRight.z; camAlign.m[6] = camUp.z; camAlign.m[10] = -camFwd.z;

        // Ergonomic handheld tilt + subtle angular inertia lag
        Mat4 localTilt = Mat4::rotationY(-0.26f - yawLag);
        localTilt = multiply(localTilt, Mat4::rotationX(-0.28f - pitchLag - (1.0f - ease) * 0.55f));
        localTilt = multiply(localTilt, Mat4::rotationZ(0.07f - walkBobX * 2.5f));

        Mat4 model = Mat4::translation(devicePos);
        model = multiply(model, camAlign);
        model = multiply(model, localTilt);

        lastModelMatrix = model;
        Mat4 mvp = multiply(viewProj, model);

        float leds[5];
        for (int i = 0; i < 5; ++i) {
            leds[i] = sensor.getLedBrightness(i);
        }

        bodyMesh.render(
            materials,
            mvp,
            model,
            camPos,
            lighting.lightDirection,
            lighting.lightColor,
            lighting.ambientColor,
            leds
        );
    }

    // Renders live dynamic digital LCD text projected onto the 3D EMF screen using TextRenderer
    void renderDisplayText(
        const Mat4& viewProj,
        float viewportW,
        float viewportH,
        TextRenderer& textRenderer
    ) const {
        if (!initialized || equipBlend < 0.75f) return;

        Vec2 topPt, botPt;
        if (!projectLocalToScreen(Vec3(0.0f, 0.0510f, 0.0178f), lastModelMatrix, viewProj, viewportW, viewportH, topPt)) return;
        if (!projectLocalToScreen(Vec3(0.0f, 0.0130f, 0.0178f), lastModelMatrix, viewProj, viewportW, viewportH, botPt)) return;

        float dx = botPt.x - topPt.x;
        float dy = botPt.y - topPt.y;
        float screenSpanY = std::sqrt(dx * dx + dy * dy);
        if (screenSpanY < 24.0f) return;

        float baseScale = clampf(screenSpanY / 115.0f, 0.26f, 1.35f);
        float alpha = clampf((equipBlend - 0.75f) * 4.0f, 0.0f, 1.0f);

        char readingBuf[32];
        char levelBuf[32];
        std::snprintf(readingBuf, sizeof(readingBuf), "%.1f MG", static_cast<double>(sensor.getReading()));
        std::snprintf(levelBuf, sizeof(levelBuf), "LVL %d %s", sensor.getLevel(), sensor.getStatusText());

        auto lerpScreen = [&](float t) -> Vec2 {
            return Vec2(topPt.x + dx * t, topPt.y + dy * t);
        };

        Vec2 rowHeader = lerpScreen(0.16f);
        Vec2 rowValue  = lerpScreen(0.49f);
        Vec2 rowLevel  = lerpScreen(0.79f);

        textRenderer.drawText(
            "EMF",
            rowHeader.x,
            rowHeader.y,
            baseScale * 0.74f,
            0.35f, 0.88f, 0.96f, 0.92f * alpha,
            TextAlign::Center,
            true
        );

        int lvl = sensor.getLevel();
        float vr = (lvl >= 4) ? 1.00f : (lvl == 3 ? 1.00f : 0.45f);
        float vg = (lvl >= 4) ? 0.42f : (lvl == 3 ? 0.92f : 0.98f);
        float vb = (lvl >= 3) ? 0.25f : 0.88f;

        textRenderer.drawText(
            readingBuf,
            rowValue.x,
            rowValue.y,
            baseScale * 1.08f,
            vr, vg, vb, 0.98f * alpha,
            TextAlign::Center,
            true
        );

        textRenderer.drawText(
            levelBuf,
            rowLevel.x,
            rowLevel.y,
            baseScale * 0.66f,
            0.55f, 0.92f, 0.96f, 0.90f * alpha,
            TextAlign::Center,
            true
        );
    }

    void shutdown() {
        if (!initialized) return;
        bodyMesh.shutdown();
        materials.shutdown();
        initialized = false;
    }
};

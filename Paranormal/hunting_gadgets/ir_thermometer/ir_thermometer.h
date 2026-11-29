#pragma once
#include <GLES3/gl3.h>
#include <cstdio>
#include <cmath>

#include "../../graphics/math3d.h"
#include "../../graphics/lighting.h"
#include "../../graphics/text_renderer.h"
#include "../../player/controller.h"
#include "../../World/21st_street/scene_geometry.h"
#include "../../World/21st_street/location_config.h"
#include "../../World/21st_street/systems/spatial_grid.h"

#include "ir_thermometer_material.h"
#include "ir_thermometer_body.h"
#include "ir_thermometer_sensor.h"

class IRThermometer {
private:
    IRThermometerMaterialLibrary materials;
    IRThermometerBodyMesh bodyMesh;
    IRThermometerSensor sensor;

    bool initialized = false;
    bool equipped = false;
    float equipBlend = 0.0f;

    float bobPhase = 0.0f;
    float idlePhase = 0.0f;
    float moveIntensity = 0.0f;
    float smoothedYaw = 0.0f;
    float smoothedPitch = 0.0f;
    float yawLag = 0.0f;
    float pitchLag = 0.0f;

    float triggerRecoil = 0.0f;
    float scanPulseTimer = 0.0f;
    bool triggerHeld = false;

    Mat4 lastModelMatrix = Mat4::identity();

    static bool projectLocalToScreen(
        const Vec3& localPt,
        const Mat4& model,
        const Mat4& viewProj,
        float viewportW,
        float viewportH,
        Vec2& outScreen
    ) {
        float wx = model.m[0] * localPt.x + model.m[4] * localPt.y + model.m[8]  * localPt.z + model.m[12];
        float wy = model.m[1] * localPt.x + model.m[5] * localPt.y + model.m[9]  * localPt.z + model.m[13];
        float wz = model.m[2] * localPt.x + model.m[6] * localPt.y + model.m[10] * localPt.z + model.m[14];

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
    bool initialize(const street21::LocationConfig& cfg, bool useDefaultTestAnomalies = false) {
        if (initialized) return true;
        if (!materials.initialize()) return false;
        if (!bodyMesh.initialize()) {
            materials.shutdown();
            return false;
        }

        if (useDefaultTestAnomalies) {
            sensor.initializeDefaultAnomalies(cfg);
        } else {
            sensor.clearColdSpots();
        }
        equipped = false;
        equipBlend = 0.0f;
        triggerRecoil = 0.0f;
        scanPulseTimer = 0.0f;
        triggerHeld = false;

        initialized = true;
        return true;
    }

    void setEquipped(bool shouldEquip) {
        equipped = shouldEquip;
        if (!shouldEquip) {
            triggerHeld = false;
        }
    }

    bool isEquipped() const { return equipped; }
    bool isVisible() const { return equipBlend > 0.01f; }

    void setTriggerHeld(bool held) {
        triggerHeld = held;
    }

    void triggerMeasurement(
        const FirstPersonController& player,
        const SceneGeometryBuffer& geom,
        const street21::LocationConfig& cfg,
        const street21::SpatialGrid2D* grid = nullptr
    ) {
        if (!initialized || !equipped) return;
        triggerRecoil = 1.0f;
        scanPulseTimer = 0.45f;
        sensor.triggerMeasurement(player.eye(), player.forward(), geom, cfg, grid);
    }

    const IRThermometerSensor& getSensor() const { return sensor; }
    IRThermometerSensor& getSensorMutable() { return sensor; }

    void update(
        float dt,
        const FirstPersonController& player,
        const SceneGeometryBuffer& geom,
        const street21::LocationConfig& cfg,
        const street21::SpatialGrid2D* grid = nullptr
    ) {
        if (!initialized || dt <= 0.0f) return;

        // Skip animation/sensor overhead when completely stowed and unequipped
        if (!equipped && equipBlend <= 0.002f) {
            equipBlend = 0.0f;
            return;
        }

        float targetBlend = equipped ? 1.0f : 0.0f;
        equipBlend += (targetBlend - equipBlend) * (1.0f - std::exp(-8.0f * dt));
        if (std::fabs(targetBlend - equipBlend) < 0.002f) {
            equipBlend = targetBlend;
        }

        if (triggerRecoil > 0.0f) {
            triggerRecoil = std::max(0.0f, triggerRecoil - dt * 5.5f);
        }
        if (scanPulseTimer > 0.0f) {
            scanPulseTimer = std::max(0.0f, scanPulseTimer - dt);
        }

        if (equipped) {
            sensor.update(dt, triggerHeld, player.eye(), player.forward(), geom, cfg, grid);
        }

        float speedMag = clampf(std::sqrt(player.moveX * player.moveX + player.moveY * player.moveY), 0.0f, 1.0f);
        moveIntensity += (speedMag - moveIntensity) * (1.0f - std::exp(-8.0f * dt));

        idlePhase += dt * 1.75f;
        if (idlePhase > 6.28318530718f) idlePhase -= 6.28318530718f;

        bobPhase += dt * (4.0f + 6.4f * moveIntensity);
        if (bobPhase > 6.28318530718f) bobPhase -= 6.28318530718f;

        float rawYawDelta = player.yaw - smoothedYaw;
        float rawPitchDelta = player.pitch - smoothedPitch;
        smoothedYaw = player.yaw;
        smoothedPitch = player.pitch;

        yawLag = clampf(yawLag + rawYawDelta * 0.32f, -0.08f, 0.08f);
        pitchLag = clampf(pitchLag + rawPitchDelta * 0.32f, -0.06f, 0.06f);

        float lagDecay = std::exp(-11.0f * dt);
        yawLag *= lagDecay;
        pitchLag *= lagDecay;
    }

    void render(
        const FirstPersonController& player,
        const Mat4& viewProj,
        const LightingSystem& lighting,
        float aspect
    ) {
        if (!initialized || !isVisible()) return;

        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        Vec3 camPos = player.eye();
        Vec3 camFwd = player.forward();
        Vec3 camRight = player.right();
        Vec3 camUp = player.up();

        float t = equipBlend;
        float ease = t * t * (3.0f - 2.0f * t);
        float holsterDrop = (1.0f - ease) * 0.32f;

        float walkBobX = std::cos(bobPhase * 0.5f) * 0.0080f * moveIntensity;
        float walkBobY = std::fabs(std::sin(bobPhase)) * 0.0090f * moveIntensity;
        float idleSwayX = std::sin(idlePhase) * 0.0018f;
        float idleSwayY = std::cos(idlePhase * 0.8f) * 0.0022f;

        float recoilBack = triggerRecoil * 0.014f;
        float recoilPitch = triggerRecoil * 0.065f;

        float aspectFactor = clampf(aspect / (1600.0f / 720.0f), 0.72f, 1.15f);
        float rightOffset = 0.175f * aspectFactor + walkBobX + idleSwayX;
        float downOffset  = 0.115f + holsterDrop - walkBobY + idleSwayY;
        float fwdOffset   = 0.355f - recoilBack;

        Vec3 devicePos =
            camPos +
            camFwd * fwdOffset +
            camRight * rightOffset -
            camUp * downOffset;

        Mat4 camAlign = Mat4::identity();
        camAlign.m[0] = camRight.x; camAlign.m[4] = camUp.x; camAlign.m[8]  = -camFwd.x;
        camAlign.m[1] = camRight.y; camAlign.m[5] = camUp.y; camAlign.m[9]  = -camFwd.y;
        camAlign.m[2] = camRight.z; camAlign.m[6] = camUp.z; camAlign.m[10] = -camFwd.z;

        Mat4 localTilt = Mat4::rotationY(-0.22f - yawLag);
        localTilt = multiply(localTilt, Mat4::rotationX(-0.08f + recoilPitch - pitchLag - (1.0f - ease) * 0.55f));
        localTilt = multiply(localTilt, Mat4::rotationZ(0.05f - walkBobX * 2.2f));

        Mat4 model = Mat4::translation(devicePos);
        model = multiply(model, camAlign);
        model = multiply(model, localTilt);

        lastModelMatrix = model;
        Mat4 mvp = multiply(viewProj, model);

        bool laserOn = triggerHeld || (scanPulseTimer > 0.0f);
        bodyMesh.render(
            materials,
            mvp,
            model,
            camPos,
            lighting.lightDirection,
            lighting.lightColor,
            lighting.ambientColor,
            laserOn
        );
    }

    void renderDisplayText(
        const Mat4& viewProj,
        float viewportW,
        float viewportH,
        TextRenderer& textRenderer
    ) const {
        if (!initialized || equipBlend < 0.75f) return;

        const float lcdTilt = -0.26f;
        const float c = std::cos(lcdTilt);
        const float s = std::sin(lcdTilt);
        auto lcdPoint = [&](float lx, float ly) -> Vec3 {
            float lz = 0.0042f;
            return Vec3(
                lx,
                0.044f + ly * c - lz * s,
                0.076f + ly * s + lz * c
            );
        };

        Vec2 topPt, botPt;
        if (!projectLocalToScreen(lcdPoint(0.0f,  0.024f), lastModelMatrix, viewProj, viewportW, viewportH, topPt)) return;
        if (!projectLocalToScreen(lcdPoint(0.0f, -0.024f), lastModelMatrix, viewProj, viewportW, viewportH, botPt)) return;

        float dx = botPt.x - topPt.x;
        float dy = botPt.y - topPt.y;
        float screenSpanY = std::sqrt(dx * dx + dy * dy);
        if (screenSpanY < 24.0f) return;

        float baseScale = clampf(screenSpanY / 118.0f, 0.28f, 1.40f);
        float alpha = clampf((equipBlend - 0.75f) * 4.0f, 0.0f, 1.0f);

        auto lerpScreen = [&](float t) -> Vec2 {
            return Vec2(topPt.x + dx * t, topPt.y + dy * t);
        };

        Vec2 rowHeader = lerpScreen(0.16f);
        Vec2 rowTemp   = lerpScreen(0.46f);
        Vec2 rowUnit   = lerpScreen(0.68f);
        Vec2 rowFooter = lerpScreen(0.86f);

        const char* headerLabel = triggerHeld ? "SCAN" : (sensor.isHoldActive() ? "HOLD" : "READY");
        textRenderer.drawText(
            headerLabel,
            rowHeader.x,
            rowHeader.y,
            baseScale * 0.66f,
            0.68f, 0.96f, 0.78f, 0.94f * alpha,
            TextAlign::Center,
            true
        );

        char tempBuf[24];
        if (sensor.isReadingValid()) {
            std::snprintf(tempBuf, sizeof(tempBuf), "%.1f", static_cast<double>(sensor.getTemperatureC()));
        } else {
            std::snprintf(tempBuf, sizeof(tempBuf), "----");
        }

        bool isColdAnomaly = sensor.isReadingValid() && (sensor.getTemperatureC() < 10.0f);
        float tr = isColdAnomaly ? 0.45f : 0.78f;
        float tg = isColdAnomaly ? 0.92f : 1.00f;
        float tb = isColdAnomaly ? 1.00f : 0.84f;

        textRenderer.drawText(
            tempBuf,
            rowTemp.x,
            rowTemp.y,
            baseScale * 1.12f,
            tr, tg, tb, 0.98f * alpha,
            TextAlign::Center,
            true
        );

        textRenderer.drawText(
            "\xC2\xB0""C",
            rowUnit.x,
            rowUnit.y,
            baseScale * 0.68f,
            0.72f, 0.96f, 0.80f, 0.94f * alpha,
            TextAlign::Center,
            true
        );

        const char* footerLabel = sensor.isHoldActive() ? "IR   HOLD" : "IR   SCAN";
        textRenderer.drawText(
            footerLabel,
            rowFooter.x,
            rowFooter.y,
            baseScale * 0.56f,
            0.64f, 0.92f, 0.74f, 0.90f * alpha,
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

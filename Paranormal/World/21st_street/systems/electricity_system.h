#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstdint>
#include "../../../graphics/math3d.h"

namespace street21 {

enum class CircuitID {
    ExteriorPorch = 0,
    FoyerHallway  = 1,
    LivingRoom    = 2,
    KitchenDining = 3,
    Bedrooms      = 4,
    BathroomStudy = 5,
    Count         = 6
};

struct CircuitBreaker {
    CircuitID id = CircuitID::ExteriorPorch;
    std::string name = "CIRCUIT";
    bool breakerOn = true;
    bool tripped = false;
    Vec3 switchWorldPos;
    int toggleTransformIndex = -1;
};

struct WallLightSwitch {
    int id = 0;
    std::string name = "Switch";
    CircuitID circuit = CircuitID::LivingRoom;
    bool switchOn = false;
    Vec3 worldPos;
    int rockerTransformIndex = -1;
    std::vector<int> controlledFixtureIds;
};

struct LightFixture {
    int id = 0;
    std::string name = "Fixture";
    CircuitID circuit = CircuitID::LivingRoom;
    Vec3 position;
    Vec3 color = Vec3(1.0f, 0.86f, 0.68f);
    float baseIntensity = 2.6f;
    float radius = 9.5f;
    bool isPowered = false;
    float flickerTimer = 0.0f;
    float flickerIntensity = 0.0f;
};

class ElectricitySystem {
private:
    bool externalGridAvailable = true;
    bool mainBreakerOn = true;
    Vec3 mainBreakerSwitchPos = Vec3(8.55f, 1.48f, -6.20f);
    int mainBreakerTransformIndex = -1;

    CircuitBreaker circuits[static_cast<int>(CircuitID::Count)];
    std::vector<WallLightSwitch> switches;
    std::vector<LightFixture> fixtures;
    std::vector<uint8_t> fixturePoweredBytes;

public:
    void clear() {
        externalGridAvailable = true;
        mainBreakerOn = true;
        mainBreakerTransformIndex = -1;
        switches.clear();
        fixtures.clear();
        fixturePoweredBytes.clear();

        const char* names[6] = {
            "EXTERIOR / PORCH",
            "FOYER / HALLWAY",
            "LIVING ROOM",
            "KITCHEN / DINING",
            "GUEST BEDROOM",
            "BATH / STUDY"
        };
        for (int i = 0; i < 6; ++i) {
            circuits[i] = CircuitBreaker{};
            circuits[i].id = static_cast<CircuitID>(i);
            circuits[i].name = names[i];
            circuits[i].breakerOn = true;
            circuits[i].tripped = false;
        }
    }

    void setMainBreakerPlacement(const Vec3& worldPos, int transformIdx) {
        mainBreakerSwitchPos = worldPos;
        mainBreakerTransformIndex = transformIdx;
    }

    void configureCircuitBreaker(CircuitID id, const Vec3& worldPos, int transformIdx, bool initialOn = true) {
        int idx = static_cast<int>(id);
        if (idx < 0 || idx >= 6) return;
        circuits[idx].switchWorldPos = worldPos;
        circuits[idx].toggleTransformIndex = transformIdx;
        circuits[idx].breakerOn = initialOn;
        circuits[idx].tripped = false;
    }

    int addLightFixture(
        const std::string& name,
        CircuitID circuit,
        const Vec3& position,
        const Vec3& color,
        float intensity,
        float radius
    ) {
        LightFixture f;
        f.id = static_cast<int>(fixtures.size());
        f.name = name;
        f.circuit = circuit;
        f.position = position;
        f.color = color;
        f.baseIntensity = intensity;
        f.radius = radius;
        f.isPowered = false;
        fixtures.push_back(f);
        fixturePoweredBytes.push_back(0);
        return f.id;
    }

    int addWallSwitch(
        const std::string& name,
        CircuitID circuit,
        const Vec3& worldPos,
        int rockerTransformIdx,
        bool initialOn,
        const std::vector<int>& fixtureIds
    ) {
        WallLightSwitch sw;
        sw.id = static_cast<int>(switches.size());
        sw.name = name;
        sw.circuit = circuit;
        sw.worldPos = worldPos;
        sw.rockerTransformIndex = rockerTransformIdx;
        sw.switchOn = initialOn;
        sw.controlledFixtureIds = fixtureIds;
        switches.push_back(sw);
        return sw.id;
    }

    // Core deterministic electrical evaluation
    void evaluateNetwork() {
        for (size_t i = 0; i < fixtures.size(); ++i) {
            fixtures[i].isPowered = false;
        }

        bool houseHasPower = externalGridAvailable && mainBreakerOn;
        if (houseHasPower) {
            for (size_t s = 0; s < switches.size(); ++s) {
                const WallLightSwitch& sw = switches[s];
                if (!sw.switchOn) continue;

                int cIdx = static_cast<int>(sw.circuit);
                if (cIdx < 0 || cIdx >= 6) continue;
                const CircuitBreaker& cb = circuits[cIdx];
                if (!cb.breakerOn || cb.tripped) continue;

                for (size_t k = 0; k < sw.controlledFixtureIds.size(); ++k) {
                    int fid = sw.controlledFixtureIds[k];
                    if (fid >= 0 && static_cast<size_t>(fid) < fixtures.size()) {
                        fixtures[static_cast<size_t>(fid)].isPowered = true;
                    }
                }
            }
        }

        for (size_t i = 0; i < fixtures.size(); ++i) {
            fixturePoweredBytes[i] = fixtures[i].isPowered ? 1 : 0;
        }
    }

    void update(float dt, std::vector<Mat4>& dynamicTransforms) {
        evaluateNetwork();

        for (size_t i = 0; i < fixtures.size(); ++i) {
            if (fixtures[i].flickerTimer > 0.0f) {
                fixtures[i].flickerTimer = std::max(0.0f, fixtures[i].flickerTimer - dt);
            }
        }

        // Update visual switch rockers & breaker lever transforms
        if (mainBreakerTransformIndex >= 0 &&
            static_cast<size_t>(mainBreakerTransformIndex) < dynamicTransforms.size()) {
            float tilt = mainBreakerOn ? 0.35f : -0.35f;
            dynamicTransforms[static_cast<size_t>(mainBreakerTransformIndex)] =
                multiply(Mat4::translation(mainBreakerSwitchPos), Mat4::rotationZ(tilt));
        }

        for (int c = 0; c < 6; ++c) {
            const CircuitBreaker& cb = circuits[c];
            if (cb.toggleTransformIndex >= 0 &&
                static_cast<size_t>(cb.toggleTransformIndex) < dynamicTransforms.size()) {
                bool active = cb.breakerOn && !cb.tripped;
                float tilt = active ? 0.32f : -0.32f;
                dynamicTransforms[static_cast<size_t>(cb.toggleTransformIndex)] =
                    multiply(Mat4::translation(cb.switchWorldPos), Mat4::rotationZ(tilt));
            }
        }

        for (size_t s = 0; s < switches.size(); ++s) {
            const WallLightSwitch& sw = switches[s];
            if (sw.rockerTransformIndex >= 0 &&
                static_cast<size_t>(sw.rockerTransformIndex) < dynamicTransforms.size()) {
                float tilt = sw.switchOn ? 0.25f : -0.25f;
                Mat4 rockerRotation = (std::fabs(sw.worldPos.x) > std::fabs(sw.worldPos.z))
                    ? Mat4::rotationZ(tilt) : Mat4::rotationX(tilt);
                dynamicTransforms[static_cast<size_t>(sw.rockerTransformIndex)] =
                    multiply(Mat4::translation(sw.worldPos), rockerRotation);
            }
        }
    }

    // Player interaction actions
    void toggleMainBreaker() {
        mainBreakerOn = !mainBreakerOn;
        evaluateNetwork();
    }

    void toggleCircuitBreaker(CircuitID id) {
        int idx = static_cast<int>(id);
        if (idx < 0 || idx >= 6) return;
        if (circuits[idx].tripped) {
            circuits[idx].tripped = false;
            circuits[idx].breakerOn = true;
        } else {
            circuits[idx].breakerOn = !circuits[idx].breakerOn;
        }
        evaluateNetwork();
    }

    void toggleWallSwitch(int switchId) {
        if (switchId < 0 || static_cast<size_t>(switchId) >= switches.size()) return;
        switches[static_cast<size_t>(switchId)].switchOn = !switches[static_cast<size_t>(switchId)].switchOn;
        evaluateNetwork();
    }

    // Future Paranormal Event Hooks (deterministic until triggered by future ghost/event director)
    void triggerPowerOutage() {
        externalGridAvailable = false;
        evaluateNetwork();
    }

    void restoreExternalPower() {
        externalGridAvailable = true;
        evaluateNetwork();
    }

    void tripCircuit(CircuitID id) {
        int idx = static_cast<int>(id);
        if (idx < 0 || idx >= 6) return;
        circuits[idx].tripped = true;
        evaluateNetwork();
    }

    void triggerFixtureFlicker(int fixtureId, float duration, float strength) {
        if (fixtureId < 0 || static_cast<size_t>(fixtureId) >= fixtures.size()) return;
        fixtures[static_cast<size_t>(fixtureId)].flickerTimer = duration;
        fixtures[static_cast<size_t>(fixtureId)].flickerIntensity = clampf(strength, 0.0f, 1.0f);
    }

    // State queries
    bool isMainBreakerOn() const { return mainBreakerOn; }
    bool hasMainPower() const { return externalGridAvailable && mainBreakerOn; }
    const Vec3& getMainBreakerPos() const { return mainBreakerSwitchPos; }

    const CircuitBreaker& getCircuit(int index) const { return circuits[index]; }
    size_t getSwitchCount() const { return switches.size(); }
    const WallLightSwitch& getSwitch(size_t i) const { return switches[i]; }
    size_t getFixtureCount() const { return fixtures.size(); }
    const LightFixture& getFixture(size_t i) const { return fixtures[i]; }
    const uint8_t* getFixturePoweredFlags() const {
        return fixturePoweredBytes.empty() ? nullptr : fixturePoweredBytes.data();
    }
};

} // namespace street21

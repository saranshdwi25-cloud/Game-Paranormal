#pragma once
#include "location_config.h"
#include "scene_builder.h"

namespace street21 {

class EnvironmentPropsBuilder {
private:
    static void buildLocalStreetLamp(SceneGeometryBuffer& localBuf) {
        SceneBuilder::appendBox(localBuf, 0.0f, 1.55f, 0.0f, 0.07f, 1.55f, 0.07f, 1.8f);
        SceneBuilder::appendBox(localBuf, 0.0f, 3.12f, 0.0f, 0.24f, 0.05f, 0.24f, 1.8f);
    }

    static void buildLocalFencePost(SceneGeometryBuffer& localBuf) {
        SceneBuilder::appendBox(localBuf, 0.0f, 0.42f, 0.0f, 0.05f, 0.42f, 0.05f, 1.8f);
    }

public:
    static void build(SceneGeometryBuffer& buf, const LocationConfig& cfg) {
        const float swY = cfg.sidewalkTopY;
        const float swZ = cfg.sidewalkCenterZ;

        // Instanced Street Lamp Posts (2 instances sharing 1 GPU prototype)
        SceneBuilder::addPrototypeInstance(
            buf, "proto_street_lamp", WorldMaterialType::RustedIronMetal, true,
            Mat4::translation(cfg.streetLampEastPos.x, swY, swZ), buildLocalStreetLamp
        );
        SceneBuilder::addColliderFromCenter(buf, cfg.streetLampEastPos.x, swZ, 0.16f, 0.16f, 0.0f, swY + 3.2f);

        SceneBuilder::addPrototypeInstance(
            buf, "proto_street_lamp", WorldMaterialType::RustedIronMetal, true,
            Mat4::translation(cfg.streetLampWestPos.x, swY, swZ), buildLocalStreetLamp
        );
        SceneBuilder::addColliderFromCenter(buf, cfg.streetLampWestPos.x, swZ, 0.16f, 0.16f, 0.0f, swY + 3.2f);

        // Instanced Front Yard Iron Fence Posts (8 instances sharing 1 GPU prototype)
        const float postXs[8] = {-8.8f, -6.4f, -4.0f, -1.6f, 1.6f, 3.6f, 7.6f, 9.0f};
        for (int i = 0; i < 8; ++i) {
            float px = postXs[i];
            float pz = cfg.drivewayZMax - 0.25f;
            SceneBuilder::addPrototypeInstance(
                buf, "proto_iron_fence_post", WorldMaterialType::RustedIronMetal, true,
                Mat4::translation(px, 0.0f, pz), buildLocalFencePost
            );
            SceneBuilder::addColliderFromCenter(buf, px, pz, 0.10f, 0.10f, 0.0f, 0.9f);
        }

        // Unique Metallic Props (Mailbox & External Electrical Meter Box)
        SceneBuilder::beginBatch(buf, WorldMaterialType::RustedIronMetal, true);
        SceneBuilder::appendBox(buf, 3.65f, swY + 0.55f, swZ, 0.04f, 0.55f, 0.04f, 2.0f);
        SceneBuilder::appendBox(buf, 3.65f, swY + 1.15f, swZ, 0.18f, 0.12f, 0.12f, 2.0f);
        SceneBuilder::appendBox(buf, cfg.houseMaxX + 0.08f, 1.45f, -5.4f, 0.08f, 0.24f, 0.16f, 2.5f);
        SceneBuilder::appendBox(buf, cfg.houseMaxX + 0.04f, 2.35f, -5.4f, 0.025f, 0.68f, 0.025f, 2.5f);
        SceneBuilder::endBatch(buf);

        // Outdoor Trash Bins & Front Garden Planters
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, true);
        SceneBuilder::appendBox(buf, 8.15f, 0.48f, 8.4f, 0.34f, 0.48f, 0.34f, 1.0f);
        SceneBuilder::addColliderFromCenter(buf, 8.15f, 8.4f, 0.38f, 0.38f, 0.0f, 1.0f);

        SceneBuilder::appendBox(buf, -4.8f, 0.22f, 8.6f, 0.75f, 0.22f, 0.42f, 1.0f);
        SceneBuilder::addColliderFromCenter(buf, -4.8f, 8.6f, 0.80f, 0.46f, 0.0f, 0.5f);
        SceneBuilder::endBatch(buf);
    }
};

} // namespace street21

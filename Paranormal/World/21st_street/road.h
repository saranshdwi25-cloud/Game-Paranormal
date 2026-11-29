#pragma once
#include "location_config.h"
#include "scene_builder.h"

namespace street21 {

class RoadBuilder {
private:
    static void buildLocalRoadDash(SceneGeometryBuffer& localBuf) {
        SceneBuilder::appendBox(localBuf, 0.0f, 0.0f, 0.0f, 1.15f, 0.003f, 0.08f, 1.0f);
    }

public:
    static void build(SceneGeometryBuffer& buf, const LocationConfig& cfg) {
        // Base damp terrain expanse (108 x 108)
        SceneBuilder::beginBatch(buf, WorldMaterialType::DampEarthGround, false);
        SceneBuilder::appendHorizontalSlab(
            buf,
            -cfg.worldHalfExtent, cfg.worldHalfExtent,
            -cfg.worldHalfExtent, cfg.worldHalfExtent,
            cfg.groundY, 0.25f,
            24, 24, 0.22f
        );
        SceneBuilder::endBatch(buf);

        // Main asphalt road surface + weathered cracks
        SceneBuilder::beginBatch(buf, WorldMaterialType::WeatheredConcrete, false);
        float rHalfW = cfg.roadWidth * 0.5f;
        float rHalfL = cfg.roadLength * 0.5f;
        SceneBuilder::appendHorizontalSlab(
            buf,
            -rHalfL, rHalfL,
            cfg.roadCenterZ - rHalfW, cfg.roadCenterZ + rHalfW,
            cfg.roadTopY + 0.015f, 0.04f,
            32, 4, 0.35f
        );

        SceneBuilder::appendBox(buf, -8.5f, cfg.roadTopY + 0.036f, cfg.roadCenterZ - 0.8f, 2.6f, 0.004f, 0.04f, 1.0f);
        SceneBuilder::appendBox(buf,  6.2f, cfg.roadTopY + 0.036f, cfg.roadCenterZ + 1.1f, 3.2f, 0.004f, 0.035f, 1.0f);
        SceneBuilder::endBatch(buf);

        // 15 Instanced Road Center Dashed Markings (1 GPU mesh, 1 glDrawElementsInstanced call)
        for (int i = -7; i <= 7; ++i) {
            float mx = static_cast<float>(i) * 5.2f;
            SceneBuilder::addPrototypeInstance(
                buf, "proto_road_dash", WorldMaterialType::WeatheredConcrete, false,
                Mat4::translation(mx, cfg.roadTopY + 0.037f, cfg.roadCenterZ),
                buildLocalRoadDash
            );
        }
    }
};

} // namespace street21

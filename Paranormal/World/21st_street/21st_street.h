#pragma once
#include <GLES3/gl3.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "../../Core/ResourceManager.h"
#include "../../graphics/openGLES.h"
#include "../../graphics/math3d.h"
#include "../../player/controller.h"
#include "location_config.h"
#include "scene_geometry.h"
#include "scene_builder.h"
#include "road.h"
#include "sidewalk.h"
#include "house_exterior.h"
#include "house_interior.h"
#include "doors.h"
#include "windows.h"
#include "furniture.h"
#include "environment_props.h"
#include "systems/door_system.h"
#include "systems/electricity_system.h"
#include "systems/light_switch.h"
#include "systems/circuit_breaker.h"
#include "systems/interaction_system.h"
#include "systems/spatial_grid.h"

using namespace street21;

class TwentyFirstStreet {
private:
    LocationConfig config;
    SceneGeometryBuffer geometry;
    std::vector<Mat4> dynamicTransforms;

    DoorSystem doorSystem;
    ElectricitySystem electricitySystem;
    WorldInteractionSystem interactionSystem;
    SpatialGrid2D spatialGrid;

    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ibo = 0;
    bool created = false;
    size_t uploadedGeometryBytes = 0;
    mutable uint32_t lastCollisionQueryCount = 0;

    void optimizeStaticBatches() {
        if (geometry.batches.size() <= 1) return;

        std::vector<uint32_t> mergedIndices;
        mergedIndices.reserve(geometry.indices.size());
        std::vector<StreetMaterialBatch> mergedBatches;
        mergedBatches.reserve(geometry.batches.size());

        std::vector<uint8_t> consumed(geometry.batches.size(), 0);

        for (size_t i = 0; i < geometry.batches.size(); ++i) {
            if (consumed[i]) continue;
            const StreetMaterialBatch& base = geometry.batches[i];
            if (base.indexCount == 0) continue;

            if (base.dynamicTransformIndex >= 0 || base.forceUnlitEmissive || base.lightFixtureIndex >= 0) {
                StreetMaterialBatch out = base;
                out.indexOffset = static_cast<uint32_t>(mergedIndices.size());
                mergedIndices.insert(
                    mergedIndices.end(),
                    geometry.indices.begin() + base.indexOffset,
                    geometry.indices.begin() + base.indexOffset + base.indexCount
                );
                mergedBatches.push_back(out);
                consumed[i] = 1;
                continue;
            }

            StreetMaterialBatch cluster = base;
            cluster.indexOffset = static_cast<uint32_t>(mergedIndices.size());
            mergedIndices.insert(
                mergedIndices.end(),
                geometry.indices.begin() + base.indexOffset,
                geometry.indices.begin() + base.indexOffset + base.indexCount
            );
            consumed[i] = 1;

            Vec3 cCenter = base.boundsCenter;
            float cRadius = base.boundsRadius;

            for (size_t j = i + 1; j < geometry.batches.size(); ++j) {
                if (consumed[j]) continue;
                const StreetMaterialBatch& cand = geometry.batches[j];
                if (cand.indexCount == 0) continue;
                if (cand.dynamicTransformIndex >= 0 || cand.forceUnlitEmissive || cand.lightFixtureIndex >= 0) continue;
                if (cand.material != base.material || cand.castsShadow != base.castsShadow) continue;

                float dist = (cand.boundsCenter - cCenter).length();
                if (dist + cand.boundsRadius <= 9.5f && cRadius <= 9.5f) {
                    mergedIndices.insert(
                        mergedIndices.end(),
                        geometry.indices.begin() + cand.indexOffset,
                        geometry.indices.begin() + cand.indexOffset + cand.indexCount
                    );
                    consumed[j] = 1;

                    if (dist > 0.001f) {
                        float newR = std::max(cRadius, dist + cand.boundsRadius);
                        cCenter = cCenter + (cand.boundsCenter - cCenter) * ((newR - cRadius) / (2.0f * dist));
                        cRadius = newR;
                    } else {
                        cRadius = std::max(cRadius, cand.boundsRadius);
                    }
                }
            }

            cluster.indexCount = static_cast<uint32_t>(mergedIndices.size()) - cluster.indexOffset;
            cluster.boundsCenter = cCenter;
            cluster.boundsRadius = cRadius;
            mergedBatches.push_back(cluster);
        }

        std::stable_sort(mergedBatches.begin(), mergedBatches.end(),
            [](const StreetMaterialBatch& a, const StreetMaterialBatch& b) {
                return static_cast<int>(a.material) < static_cast<int>(b.material);
            });

        geometry.indices.swap(mergedIndices);
        geometry.batches.swap(mergedBatches);
    }

    void uploadInstancedPrototypes(ResourceManager& resources) {
        for (size_t i = 0; i < geometry.instancedPrototypes.size(); ++i) {
            InstancedPrototypeSpec& spec = geometry.instancedPrototypes[i];
            if (spec.localVertices.empty() || spec.localIndices.empty() || spec.instanceTransforms.empty()) {
                continue;
            }

            CachedMeshPrototype* existing = resources.getPrototype(spec.key);
            if (existing != nullptr) {
                continue;
            }

            // Compute local bounding sphere
            Vec3 minL( 1e9f,  1e9f,  1e9f);
            Vec3 maxL(-1e9f, -1e9f, -1e9f);
            for (size_t v = 0; v < spec.localVertices.size(); ++v) {
                const StreetVertex& sv = spec.localVertices[v];
                minL.x = std::min(minL.x, sv.px);
                minL.y = std::min(minL.y, sv.py);
                minL.z = std::min(minL.z, sv.pz);
                maxL.x = std::max(maxL.x, sv.px);
                maxL.y = std::max(maxL.y, sv.py);
                maxL.z = std::max(maxL.z, sv.pz);
            }
            Vec3 localCenter = (minL + maxL) * 0.5f;
            float localMaxR2 = 0.0f;
            for (size_t v = 0; v < spec.localVertices.size(); ++v) {
                const StreetVertex& sv = spec.localVertices[v];
                Vec3 d(sv.px - localCenter.x, sv.py - localCenter.y, sv.pz - localCenter.z);
                localMaxR2 = std::max(localMaxR2, dot3(d, d));
            }
            float localRadius = std::sqrt(localMaxR2) + 0.05f;

            // Compute world-space bounding sphere enclosing all instances for frustum culling
            Vec3 minW( 1e9f,  1e9f,  1e9f);
            Vec3 maxW(-1e9f, -1e9f, -1e9f);
            for (size_t k = 0; k < spec.instanceTransforms.size(); ++k) {
                const Mat4& m = spec.instanceTransforms[k];
                Vec3 wc(
                    m.m[0] * localCenter.x + m.m[4] * localCenter.y + m.m[8]  * localCenter.z + m.m[12],
                    m.m[1] * localCenter.x + m.m[5] * localCenter.y + m.m[9]  * localCenter.z + m.m[13],
                    m.m[2] * localCenter.x + m.m[6] * localCenter.y + m.m[10] * localCenter.z + m.m[14]
                );
                minW.x = std::min(minW.x, wc.x - localRadius);
                minW.y = std::min(minW.y, wc.y - localRadius);
                minW.z = std::min(minW.z, wc.z - localRadius);
                maxW.x = std::max(maxW.x, wc.x + localRadius);
                maxW.y = std::max(maxW.y, wc.y + localRadius);
                maxW.z = std::max(maxW.z, wc.z + localRadius);
            }
            Vec3 worldCenter = (minW + maxW) * 0.5f;
            float worldRadius = (maxW - minW).length() * 0.5f + 0.1f;

            size_t vbBytes = spec.localVertices.size() * sizeof(StreetVertex);
            size_t ibBytes = spec.localIndices.size() * sizeof(uint32_t);
            size_t instBytes = spec.instanceTransforms.size() * sizeof(Mat4);

            CachedMeshPrototype proto;
            proto.key = spec.key;
            proto.vao = gles::createVertexArray();
            proto.vbo = gles::createBuffer(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vbBytes), spec.localVertices.data(), GL_STATIC_DRAW);
            proto.ibo = gles::createBuffer(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(ibBytes), spec.localIndices.data(), GL_STATIC_DRAW);
            proto.instanceVbo = gles::createBuffer(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instBytes), spec.instanceTransforms.data(), GL_STATIC_DRAW);
            proto.indexCount = static_cast<uint32_t>(spec.localIndices.size());
            proto.instanceCount = static_cast<uint32_t>(spec.instanceTransforms.size());
            proto.materialType = static_cast<int>(spec.material);
            proto.castsShadow = spec.castsShadow;
            proto.localBoundsCenter = localCenter;
            proto.localBoundsRadius = localRadius;
            proto.worldBoundsCenter = worldCenter;
            proto.worldBoundsRadius = worldRadius;

            resources.recordBufferCreated(vbBytes);
            resources.recordBufferCreated(ibBytes);
            resources.recordBufferCreated(instBytes);
            uploadedGeometryBytes += (vbBytes + ibBytes + instBytes);

            glBindVertexArray(proto.vao);
            glBindBuffer(GL_ARRAY_BUFFER, proto.vbo);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(0));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(3 * sizeof(float)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(6 * sizeof(float)));
            glEnableVertexAttribArray(3);
            glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(9 * sizeof(float)));

            // Per-instance mat4 attribute across locations 4, 5, 6, 7 (divisor = 1)
            glBindBuffer(GL_ARRAY_BUFFER, proto.instanceVbo);
            for (int col = 0; col < 4; ++col) {
                GLuint loc = static_cast<GLuint>(4 + col);
                glEnableVertexAttribArray(loc);
                glVertexAttribPointer(
                    loc,
                    4,
                    GL_FLOAT,
                    GL_FALSE,
                    sizeof(Mat4),
                    reinterpret_cast<const void*>(static_cast<uintptr_t>(col * 4 * sizeof(float)))
                );
                glVertexAttribDivisor(loc, 1);
            }

            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, proto.ibo);
            glBindVertexArray(0);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

            resources.registerPrototype(proto);

            // Free temporary CPU-side prototype buffers immediately after GPU upload
            std::vector<StreetVertex>().swap(spec.localVertices);
            std::vector<uint32_t>().swap(spec.localIndices);
            std::vector<Mat4>().swap(spec.instanceTransforms);
        }
        std::vector<InstancedPrototypeSpec>().swap(geometry.instancedPrototypes);
    }

    void buildElectricalNetwork() {
        electricitySystem.clear();
        const float fy = config.floorTopY;
        const float ceilY = fy + config.wallHeight;
        const float swH = fy + 1.32f;

        CircuitBreakerPanelBuilder::build(
            geometry,
            dynamicTransforms,
            electricitySystem,
            Vec3(6.12f, fy + 1.38f, -5.35f)
        );

        int fPorch   = LightSwitchBuilder::buildWallLanternFixture(geometry, electricitySystem, "Porch Lantern",   CircuitID::ExteriorPorch, config.porchLightPos, Vec3(1.0f, 0.72f, 0.36f), 2.4f, 12.0f);
        int fStreetE = LightSwitchBuilder::buildWallLanternFixture(geometry, electricitySystem, "East Streetlamp", CircuitID::ExteriorPorch, config.streetLampEastPos, Vec3(0.88f, 0.92f, 1.0f), 2.2f, 15.0f);
        int fStreetW = LightSwitchBuilder::buildWallLanternFixture(geometry, electricitySystem, "West Streetlamp", CircuitID::ExteriorPorch, config.streetLampWestPos, Vec3(0.88f, 0.92f, 1.0f), 2.2f, 15.0f);

        int fFoyer   = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Foyer Ceiling",   CircuitID::FoyerHallway,  Vec3(0.0f,  ceilY,  5.85f), Vec3(1.0f, 0.84f, 0.62f), 2.4f, 8.5f);
        int fHall    = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Hallway Ceiling", CircuitID::FoyerHallway,  Vec3(0.0f,  ceilY, -2.20f), Vec3(1.0f, 0.84f, 0.62f), 2.4f, 9.0f);
        int fLiving  = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Living Room",     CircuitID::LivingRoom,    Vec3(-5.5f, ceilY,  4.00f), Vec3(1.0f, 0.86f, 0.66f), 3.0f, 10.5f);
        int fDining  = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Dining Pendant",  CircuitID::KitchenDining, Vec3(5.5f,  ceilY,  4.50f), Vec3(1.0f, 0.84f, 0.62f), 2.8f, 9.5f);
        int fKitchen = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Kitchen Ceiling", CircuitID::KitchenDining, Vec3(5.6f,  ceilY, -0.80f), Vec3(0.95f, 0.97f, 1.0f), 3.0f, 9.5f);
        int fStudy   = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Study Lamp",      CircuitID::BathroomStudy, Vec3(-5.5f, ceilY, -1.35f), Vec3(1.0f, 0.85f, 0.64f), 2.5f, 8.5f);
        int fBedroom = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Bedroom Ceiling", CircuitID::Bedrooms,      Vec3(-5.5f, ceilY, -5.35f), Vec3(1.0f, 0.82f, 0.60f), 2.6f, 9.0f);
        int fBath    = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Bathroom Light",  CircuitID::BathroomStudy, Vec3(4.0f,  ceilY, -5.35f), Vec3(0.92f, 0.96f, 1.0f), 2.5f, 8.0f);
        int fUtility = LightSwitchBuilder::buildCeilingFixture(geometry, electricitySystem, "Utility Light",   CircuitID::KitchenDining, Vec3(7.5f,  ceilY, -5.35f), Vec3(0.95f, 0.97f, 1.0f), 2.4f, 7.5f);

        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Porch & Street", CircuitID::ExteriorPorch,
            Vec3(-1.05f, swH, 7.36f), WallMountFacing::North,
            true, {fPorch, fStreetE, fStreetW}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Foyer & Hall", CircuitID::FoyerHallway,
            Vec3(1.05f, swH, 7.36f), WallMountFacing::North,
            true, {fFoyer, fHall}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Living Room", CircuitID::LivingRoom,
            Vec3(-2.10f, swH, 4.85f), WallMountFacing::West,
            false, {fLiving}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Dining Room", CircuitID::KitchenDining,
            Vec3(2.10f, swH, 4.85f), WallMountFacing::East,
            false, {fDining}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Kitchen", CircuitID::KitchenDining,
            Vec3(7.05f, swH, 1.40f), WallMountFacing::North,
            false, {fKitchen}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Study", CircuitID::BathroomStudy,
            Vec3(-2.10f, swH, -0.45f), WallMountFacing::West,
            false, {fStudy}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Bedroom", CircuitID::Bedrooms,
            Vec3(-2.10f, swH, -4.40f), WallMountFacing::West,
            false, {fBedroom}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Bathroom", CircuitID::BathroomStudy,
            Vec3(2.10f, swH, -4.40f), WallMountFacing::East,
            false, {fBath}
        );
        LightSwitchBuilder::buildWallSwitch(
            geometry, dynamicTransforms, electricitySystem,
            "Utility Room", CircuitID::KitchenDining,
            Vec3(6.45f, swH, -3.30f), WallMountFacing::North,
            true, {fUtility}
        );

        electricitySystem.evaluateNetwork();
    }

public:
    const LocationConfig& getConfig() const { return config; }
    const SceneGeometryBuffer& getGeometry() const { return geometry; }
    const std::vector<Mat4>& getDynamicTransforms() const { return dynamicTransforms; }
    const DoorSystem& getDoorSystem() const { return doorSystem; }
    const ElectricitySystem& getElectricitySystem() const { return electricitySystem; }
    const WorldInteractionSystem& getInteractionSystem() const { return interactionSystem; }
    const SpatialGrid2D& getSpatialGrid() const { return spatialGrid; }
    uint32_t getLastCollisionQueryCount() const { return lastCollisionQueryCount; }
    size_t getGeometryGpuBytes() const { return uploadedGeometryBytes; }

    WorldRenderData getRenderData() const {
        WorldRenderData data;
        data.vao = vao;
        data.vbo = vbo;
        data.ibo = ibo;
        data.indexType = GL_UNSIGNED_INT;
        data.batches = geometry.batches.empty() ? nullptr : geometry.batches.data();
        data.batchCount = geometry.batches.size();
        data.dynamicTransforms = dynamicTransforms.empty() ? nullptr : dynamicTransforms.data();
        data.dynamicTransformCount = dynamicTransforms.size();
        data.fixturePoweredFlags = electricitySystem.getFixturePoweredFlags();
        data.fixtureCount = electricitySystem.getFixtureCount();
        data.worldTransform = Mat4::identity();
        return data;
    }

    bool create(ResourceManager& resources) {
        if (created) return true;
        geometry.clear();
        dynamicTransforms.clear();
        doorSystem.clear();
        uploadedGeometryBytes = 0;

        geometry.vertices.reserve(8192);
        geometry.indices.reserve(16384);
        geometry.batches.reserve(128);
        geometry.colliders.reserve(128);

        RoadBuilder::build(geometry, config);
        SidewalkBuilder::build(geometry, config);
        HouseExteriorBuilder::build(geometry, config);
        HouseInteriorBuilder::build(geometry, config);
        DoorsBuilder::build(geometry, dynamicTransforms, doorSystem, config);
        WindowsBuilder::build(geometry, config);
        FurnitureBuilder::build(geometry, config);
        EnvironmentPropsBuilder::build(geometry, config);
        buildElectricalNetwork();

        optimizeStaticBatches();
        uploadInstancedPrototypes(resources);

        spatialGrid.build(geometry.colliders);
        doorSystem.syncAllTransformsAndColliders(dynamicTransforms, geometry, &spatialGrid);

        size_t vbBytes = geometry.vertices.size() * sizeof(StreetVertex);
        size_t ibBytes = geometry.indices.size() * sizeof(uint32_t);
        uploadedGeometryBytes += (vbBytes + ibBytes);

        vao = gles::createVertexArray();
        vbo = gles::createBuffer(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(vbBytes),
            geometry.vertices.data(),
            GL_STATIC_DRAW
        );
        ibo = gles::createBuffer(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(ibBytes),
            geometry.indices.data(),
            GL_STATIC_DRAW
        );

        resources.recordBufferCreated(vbBytes);
        resources.recordBufferCreated(ibBytes);

        if (!vao || !vbo || !ibo) {
            destroy();
            return false;
        }

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(0));

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(3 * sizeof(float)));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(6 * sizeof(float)));

        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(StreetVertex), reinterpret_cast<const void*>(9 * sizeof(float)));

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

        // Keep the CPU-side world mesh after upload. Surface-based investigation
        // tools (currently the DOTS projector) raycast against this exact geometry.
        // The data is immutable after world creation; retaining it avoids rebuilding
        // a second collision mesh and keeps projection generation placement-only.
        // This costs a small amount of RAM, but prevents an empty raycast scene.

        created = true;
        return true;
    }

    void update(float dt, const FirstPersonController& player) {
        doorSystem.update(dt, dynamicTransforms, geometry, &spatialGrid, &player.position);
        electricitySystem.update(dt, dynamicTransforms);
        interactionSystem.updateTarget(player, doorSystem, electricitySystem, geometry);
    }

    bool interactWithTarget() {
        return interactionSystem.triggerInteraction(doorSystem, electricitySystem);
    }

    float sampleGroundEyeHeight(float x, float z) const {
        const float eyeOffset = 1.70f;
        bool insideHouseXZ = (x >= config.houseMinX + 0.12f && x <= config.houseMaxX - 0.12f &&
                              z >= config.houseMinZ + 0.12f && z <= config.houseMaxZ - 0.12f);
        if (insideHouseXZ) {
            return config.floorTopY + eyeOffset;
        }

        bool onPorchXZ = (x >= config.porchMinX && x <= config.porchMaxX &&
                          z >= config.porchMinZ && z <= config.porchMaxZ);
        if (onPorchXZ) {
            return config.porchTopY + eyeOffset;
        }

        bool onSidewalkXZ = (z >= config.sidewalkCenterZ - config.sidewalkDepth * 0.5f &&
                             z <= config.sidewalkCenterZ + config.sidewalkDepth * 0.5f &&
                             x >= -42.0f && x <= 42.0f);
        if (onSidewalkXZ) {
            return config.sidewalkTopY + eyeOffset;
        }

        return config.groundY + eyeOffset;
    }

    void resolvePlayerCollision(Vec3& pos, float radius = 0.34f) const {
        float limit = config.worldHalfExtent - 1.5f;
        pos.x = clampf(pos.x, -limit, limit);
        pos.z = clampf(pos.z, -limit, limit);

        lastCollisionQueryCount = spatialGrid.resolveCircleCollision(geometry.colliders, pos, radius);
        pos.y = sampleGroundEyeHeight(pos.x, pos.z);
    }

    void destroy() {
        gles::deleteVertexArray(vao);
        gles::deleteBuffer(vbo);
        gles::deleteBuffer(ibo);
        geometry.clear();
        dynamicTransforms.clear();
        doorSystem.clear();
        electricitySystem.clear();
        created = false;
    }
};

#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <string>
#include <cstdint>
#include "../../graphics/math3d.h"
#include "../../graphics/material_system.h"

struct StreetVertex {
    float px, py, pz;
    float nx, ny, nz;
    float tx, ty, tz;
    float u, v;
};

struct StreetMaterialBatch {
    WorldMaterialType material = WorldMaterialType::DampEarthGround;
    uint32_t indexOffset = 0;
    uint32_t indexCount = 0;
    bool castsShadow = true;
    int dynamicTransformIndex = -1; // -1 = static world identity; >= 0 indexes dynamicTransforms
    bool forceUnlitEmissive = false; // If true, overrides emissive to 0 when associated light is OFF
    int lightFixtureIndex = -1;      // >= 0 links emissive bulb batch to LightFixture power state

    Vec3 boundsCenter = Vec3(0.0f, 0.0f, 0.0f);
    float boundsRadius = 100.0f;
};

struct InstancedPrototypeSpec {
    std::string key;
    WorldMaterialType material = WorldMaterialType::AgedTimberWood;
    bool castsShadow = true;
    std::vector<StreetVertex> localVertices;
    std::vector<uint32_t> localIndices;
    std::vector<Mat4> instanceTransforms;
};

struct ColliderBox2D {
    float minX, maxX;
    float minZ, maxZ;
    float minY, maxY;
    int dynamicDoorIndex;

    ColliderBox2D()
        : minX(0.0f), maxX(0.0f), minZ(0.0f), maxZ(0.0f), minY(0.0f), maxY(3.3f), dynamicDoorIndex(-1) {}

    ColliderBox2D(float x0, float x1, float z0, float z1, float y0, float y1, int doorIdx = -1)
        : minX(x0), maxX(x1), minZ(z0), maxZ(z1), minY(y0), maxY(y1), dynamicDoorIndex(doorIdx) {}
};

struct WindowRecord {
    Vec3 centerPos;
    float width = 1.20f;
    float height = 1.20f;
    float yaw = 0.0f;

    WindowRecord() : centerPos(0.0f, 0.0f, 0.0f), width(1.20f), height(1.20f), yaw(0.0f) {}
    WindowRecord(const Vec3& pos, float w, float h, float y)
        : centerPos(pos), width(w), height(h), yaw(y) {}
};

struct WorldRenderData {
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ibo = 0;
    GLenum indexType = GL_UNSIGNED_INT;
    const StreetMaterialBatch* batches = nullptr;
    size_t batchCount = 0;
    const Mat4* dynamicTransforms = nullptr;
    size_t dynamicTransformCount = 0;
    const uint8_t* fixturePoweredFlags = nullptr;
    size_t fixtureCount = 0;
    Mat4 worldTransform = Mat4::identity();
};

struct SceneGeometryBuffer {
    std::vector<StreetVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<StreetMaterialBatch> batches;
    std::vector<InstancedPrototypeSpec> instancedPrototypes;
    std::vector<ColliderBox2D> colliders;
    std::vector<WindowRecord> windows;

    void clear() {
        vertices.clear();
        indices.clear();
        batches.clear();
        instancedPrototypes.clear();
        colliders.clear();
        windows.clear();
    }
};

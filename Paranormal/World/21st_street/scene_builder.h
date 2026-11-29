#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include "scene_geometry.h"

namespace street21 {

class SceneBuilder {
public:
    static void beginBatch(
        SceneGeometryBuffer& buf,
        WorldMaterialType mat,
        bool castsShadow = true,
        int dynamicTransformIdx = -1,
        int lightFixtureIdx = -1
    ) {
        StreetMaterialBatch batch;
        batch.material = mat;
        batch.indexOffset = static_cast<uint32_t>(buf.indices.size());
        batch.indexCount = 0;
        batch.castsShadow = castsShadow;
        batch.dynamicTransformIndex = dynamicTransformIdx;
        batch.lightFixtureIndex = lightFixtureIdx;
        batch.forceUnlitEmissive = (lightFixtureIdx >= 0);
        buf.batches.push_back(batch);
    }

    static void endBatch(SceneGeometryBuffer& buf) {
        if (buf.batches.empty()) return;
        StreetMaterialBatch& batch = buf.batches.back();
        uint32_t total = static_cast<uint32_t>(buf.indices.size());
        batch.indexCount = (total > batch.indexOffset) ? (total - batch.indexOffset) : 0;

        if (batch.indexCount == 0) {
            batch.boundsCenter = Vec3(0.0f, 0.0f, 0.0f);
            batch.boundsRadius = 0.0f;
            return;
        }

        Vec3 minP( 1e9f,  1e9f,  1e9f);
        Vec3 maxP(-1e9f, -1e9f, -1e9f);
        uint32_t endIdx = batch.indexOffset + batch.indexCount;
        for (uint32_t i = batch.indexOffset; i < endIdx; ++i) {
            const StreetVertex& v = buf.vertices[buf.indices[i]];
            minP.x = std::min(minP.x, v.px);
            minP.y = std::min(minP.y, v.py);
            minP.z = std::min(minP.z, v.pz);
            maxP.x = std::max(maxP.x, v.px);
            maxP.y = std::max(maxP.y, v.py);
            maxP.z = std::max(maxP.z, v.pz);
        }

        Vec3 center = (minP + maxP) * 0.5f;
        float maxDistSq = 0.0f;
        for (uint32_t i = batch.indexOffset; i < endIdx; ++i) {
            const StreetVertex& v = buf.vertices[buf.indices[i]];
            Vec3 d(v.px - center.x, v.py - center.y, v.pz - center.z);
            maxDistSq = std::max(maxDistSq, dot3(d, d));
        }

        batch.boundsCenter = center;
        batch.boundsRadius = std::sqrt(maxDistSq) + 0.05f;
    }

    // Registers or appends an instance transform to a shared mesh prototype (built once, instanced on GPU)
    template <typename BuildLocalFn>
    static void addPrototypeInstance(
        SceneGeometryBuffer& buf,
        const std::string& prototypeKey,
        WorldMaterialType mat,
        bool castsShadow,
        const Mat4& instanceTransform,
        BuildLocalFn buildLocalMesh
    ) {
        for (size_t i = 0; i < buf.instancedPrototypes.size(); ++i) {
            if (buf.instancedPrototypes[i].key == prototypeKey) {
                buf.instancedPrototypes[i].instanceTransforms.push_back(instanceTransform);
                return;
            }
        }

        SceneGeometryBuffer localBuf;
        buildLocalMesh(localBuf);

        InstancedPrototypeSpec spec;
        spec.key = prototypeKey;
        spec.material = mat;
        spec.castsShadow = castsShadow;
        spec.localVertices.swap(localBuf.vertices);
        spec.localIndices.swap(localBuf.indices);
        spec.instanceTransforms.push_back(instanceTransform);
        buf.instancedPrototypes.push_back(std::move(spec));
    }

    static int addCollider(
        SceneGeometryBuffer& buf,
        float minX, float maxX,
        float minZ, float maxZ,
        float minY = 0.0f, float maxY = 3.3f,
        int dynamicDoorIdx = -1
    ) {
        int idx = static_cast<int>(buf.colliders.size());
        buf.colliders.push_back({minX, maxX, minZ, maxZ, minY, maxY, dynamicDoorIdx});
        return idx;
    }

    static int addColliderFromCenter(
        SceneGeometryBuffer& buf,
        float cx, float cz,
        float hx, float hz,
        float minY = 0.0f, float maxY = 3.3f,
        int dynamicDoorIdx = -1
    ) {
        return addCollider(buf, cx - hx, cx + hx, cz - hz, cz + hz, minY, maxY, dynamicDoorIdx);
    }

    static void appendQuad(
        SceneGeometryBuffer& buf,
        const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3,
        const Vec3& normal,
        const Vec3& tangent,
        float u0, float v0, float u1, float v1
    ) {
        uint32_t base = static_cast<uint32_t>(buf.vertices.size());
        buf.vertices.push_back({p0.x, p0.y, p0.z, normal.x, normal.y, normal.z, tangent.x, tangent.y, tangent.z, u0, v0});
        buf.vertices.push_back({p1.x, p1.y, p1.z, normal.x, normal.y, normal.z, tangent.x, tangent.y, tangent.z, u1, v0});
        buf.vertices.push_back({p2.x, p2.y, p2.z, normal.x, normal.y, normal.z, tangent.x, tangent.y, tangent.z, u1, v1});
        buf.vertices.push_back({p3.x, p3.y, p3.z, normal.x, normal.y, normal.z, tangent.x, tangent.y, tangent.z, u0, v1});

        buf.indices.push_back(base + 0);
        buf.indices.push_back(base + 1);
        buf.indices.push_back(base + 2);
        buf.indices.push_back(base + 0);
        buf.indices.push_back(base + 2);
        buf.indices.push_back(base + 3);
    }

    static void appendBox(
        SceneGeometryBuffer& buf,
        float cx, float cy, float cz,
        float hx, float hy, float hz,
        float uvScale = 0.5f
    ) {
        float x0 = cx - hx, x1 = cx + hx;
        float y0 = cy - hy, y1 = cy + hy;
        float z0 = cz - hz, z1 = cz + hz;

        float uw = (x1 - x0) * uvScale;
        float vh = (y1 - y0) * uvScale;
        float ud = (z1 - z0) * uvScale;

        appendQuad(buf, Vec3(x0,y0,z1), Vec3(x1,y0,z1), Vec3(x1,y1,z1), Vec3(x0,y1,z1),
                   Vec3(0,0,1), Vec3(1,0,0), 0,0, uw,vh);
        appendQuad(buf, Vec3(x1,y0,z0), Vec3(x0,y0,z0), Vec3(x0,y1,z0), Vec3(x1,y1,z0),
                   Vec3(0,0,-1), Vec3(-1,0,0), 0,0, uw,vh);
        appendQuad(buf, Vec3(x1,y0,z1), Vec3(x1,y0,z0), Vec3(x1,y1,z0), Vec3(x1,y1,z1),
                   Vec3(1,0,0), Vec3(0,0,-1), 0,0, ud,vh);
        appendQuad(buf, Vec3(x0,y0,z0), Vec3(x0,y0,z1), Vec3(x0,y1,z1), Vec3(x0,y1,z0),
                   Vec3(-1,0,0), Vec3(0,0,1), 0,0, ud,vh);
        appendQuad(buf, Vec3(x0,y1,z1), Vec3(x1,y1,z1), Vec3(x1,y1,z0), Vec3(x0,y1,z0),
                   Vec3(0,1,0), Vec3(1,0,0), 0,0, uw,ud);
        appendQuad(buf, Vec3(x0,y0,z0), Vec3(x1,y0,z0), Vec3(x1,y0,z1), Vec3(x0,y0,z1),
                   Vec3(0,-1,0), Vec3(1,0,0), 0,0, uw,ud);
    }

    static void appendHorizontalSlab(
        SceneGeometryBuffer& buf,
        float minX, float maxX,
        float minZ, float maxZ,
        float topY, float thickness,
        int tilesX, int tilesZ,
        float uvScale = 0.25f
    ) {
        float w = maxX - minX;
        float d = maxZ - minZ;
        float stepX = w / static_cast<float>(tilesX);
        float stepZ = d / static_cast<float>(tilesZ);

        uint32_t base = static_cast<uint32_t>(buf.vertices.size());
        int cols = tilesX + 1;
        int rows = tilesZ + 1;

        for (int r = 0; r < rows; ++r) {
            float pz = minZ + static_cast<float>(r) * stepZ;
            for (int c = 0; c < cols; ++c) {
                float px = minX + static_cast<float>(c) * stepX;
                buf.vertices.push_back({
                    px, topY, pz,
                    0.0f, 1.0f, 0.0f,
                    1.0f, 0.0f, 0.0f,
                    px * uvScale, pz * uvScale
                });
            }
        }

        for (int r = 0; r < tilesZ; ++r) {
            for (int c = 0; c < tilesX; ++c) {
                uint32_t a = base + static_cast<uint32_t>(r * cols + c);
                uint32_t b = a + 1;
                uint32_t cIdx = a + static_cast<uint32_t>(cols);
                uint32_t dIdx = cIdx + 1;

                buf.indices.push_back(a); buf.indices.push_back(cIdx); buf.indices.push_back(b);
                buf.indices.push_back(b); buf.indices.push_back(cIdx); buf.indices.push_back(dIdx);
            }
        }

        float botY = topY - thickness;
        appendQuad(buf, Vec3(minX, botY, maxZ), Vec3(maxX, botY, maxZ), Vec3(maxX, topY, maxZ), Vec3(minX, topY, maxZ),
                   Vec3(0,0,1), Vec3(1,0,0), 0,0, w*uvScale, thickness*uvScale);
        appendQuad(buf, Vec3(maxX, botY, minZ), Vec3(minX, botY, minZ), Vec3(minX, topY, minZ), Vec3(maxX, topY, minZ),
                   Vec3(0,0,-1), Vec3(-1,0,0), 0,0, w*uvScale, thickness*uvScale);
        appendQuad(buf, Vec3(maxX, botY, maxZ), Vec3(maxX, botY, minZ), Vec3(maxX, topY, minZ), Vec3(maxX, topY, maxZ),
                   Vec3(1,0,0), Vec3(0,0,-1), 0,0, d*uvScale, thickness*uvScale);
        appendQuad(buf, Vec3(minX, botY, minZ), Vec3(minX, botY, maxZ), Vec3(minX, topY, maxZ), Vec3(minX, topY, minZ),
                   Vec3(-1,0,0), Vec3(0,0,1), 0,0, d*uvScale, thickness*uvScale);
    }

    static void appendWallX(
        SceneGeometryBuffer& buf,
        float x0, float x1,
        float zCenter, float thickness,
        float yBottom, float yTop,
        bool addCollision,
        float uvScale = 0.55f
    ) {
        if (x1 <= x0 + 0.001f) return;
        float cx = (x0 + x1) * 0.5f;
        float hx = (x1 - x0) * 0.5f;
        float cy = (yBottom + yTop) * 0.5f;
        float hy = (yTop - yBottom) * 0.5f;
        appendBox(buf, cx, cy, zCenter, hx, hy, thickness * 0.5f, uvScale);
        if (addCollision) {
            addCollider(buf, x0, x1, zCenter - thickness * 0.5f, zCenter + thickness * 0.5f, yBottom, yTop);
        }
    }

    static void appendWallZ(
        SceneGeometryBuffer& buf,
        float z0, float z1,
        float xCenter, float thickness,
        float yBottom, float yTop,
        bool addCollision,
        float uvScale = 0.55f
    ) {
        if (z1 <= z0 + 0.001f) return;
        float cz = (z0 + z1) * 0.5f;
        float hz = (z1 - z0) * 0.5f;
        float cy = (yBottom + yTop) * 0.5f;
        float hy = (yTop - yBottom) * 0.5f;
        appendBox(buf, xCenter, cy, cz, thickness * 0.5f, hy, hz, uvScale);
        if (addCollision) {
            addCollider(buf, xCenter - thickness * 0.5f, xCenter + thickness * 0.5f, z0, z1, yBottom, yTop);
        }
    }

    static void appendWindowWallX(
        SceneGeometryBuffer& buf,
        float wx0, float wx1,
        float zCenter, float thickness,
        float floorY, float wallH,
        float sillH, float headH,
        float uvScale = 0.55f
    ) {
        float wcx = (wx0 + wx1) * 0.5f;
        float whx = (wx1 - wx0) * 0.5f;
        appendBox(buf, wcx, floorY + sillH * 0.5f, zCenter, whx, sillH * 0.5f, thickness * 0.5f, uvScale);
        float topSlabH = wallH - headH;
        appendBox(buf, wcx, floorY + headH + topSlabH * 0.5f, zCenter, whx, topSlabH * 0.5f, thickness * 0.5f, uvScale);
        addCollider(buf, wx0, wx1, zCenter - thickness * 0.5f, zCenter + thickness * 0.5f, 0.0f, floorY + wallH);
    }

    static void appendWindowWallZ(
        SceneGeometryBuffer& buf,
        float wz0, float wz1,
        float xCenter, float thickness,
        float floorY, float wallH,
        float sillH, float headH,
        float uvScale = 0.55f
    ) {
        float wcz = (wz0 + wz1) * 0.5f;
        float whz = (wz1 - wz0) * 0.5f;
        appendBox(buf, xCenter, floorY + sillH * 0.5f, wcz, thickness * 0.5f, sillH * 0.5f, whz, uvScale);
        float topSlabH = wallH - headH;
        appendBox(buf, xCenter, floorY + headH + topSlabH * 0.5f, wcz, thickness * 0.5f, topSlabH * 0.5f, whz, uvScale);
        addCollider(buf, xCenter - thickness * 0.5f, xCenter + thickness * 0.5f, wz0, wz1, 0.0f, floorY + wallH);
    }
};

} // namespace street21

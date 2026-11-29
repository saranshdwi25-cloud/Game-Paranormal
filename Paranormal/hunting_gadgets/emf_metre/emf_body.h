#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include "../../graphics/openGLES.h"
#include "../../graphics/math3d.h"
#include "emf_material.h"

struct EMFVertex {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
};

struct EMFGlowVertex {
    float px, py, pz;
    float u, v;
};

struct EMFSubMesh {
    EMFMaterialType material = EMFMaterialType::MattePlastic;
    GLsizei indexOffset = 0;
    GLsizei indexCount = 0;
    int ledIndex = -1; // -1 for non-LED geometry, 0..4 for individual LEDs
};

// Procedural 3D mesh generator for a detailed handheld EMF meter:
// - Chamfered ergonomic ABS casing with raised protective perimeter bezel
// - Recessed backlit LCD cavity + glass cover
// - 5 individual LED bezels, dome lenses, and additive glow halos
// - Textured knurled side grips + lower grip grooves
// - Recessed tactile control buttons
// - Corner Phillips-style screws
// - Stepped metallic antenna base, tapered telescopic mast, and spherical tip
class EMFBodyMesh {
private:
    GLuint bodyVao = 0;
    GLuint vbo = 0;
    GLuint ibo = 0;
    GLuint glowVao = 0;
    GLuint glowVbo = 0;
    GLuint glowIbo = 0;

    std::vector<EMFSubMesh> subMeshes;
    GLsizei ledGlowIndexCount[5] = {0, 0, 0, 0, 0};
    GLsizei ledGlowIndexOffset[5] = {0, 0, 0, 0, 0};

    // Device local dimensions (in meters):
    // X: width (-0.042 to +0.042 => 8.4 cm)
    // Y: height (-0.088 to +0.088 => 17.6 cm body + antenna above +0.088)
    // Z: depth (-0.017 to +0.017 => 3.4 cm thickness, +Z faces player)

    static void appendQuad(
        std::vector<EMFVertex>& verts,
        std::vector<unsigned short>& indices,
        const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3,
        const Vec3& normal,
        float u0, float v0, float u1, float v1
    ) {
        unsigned short base = static_cast<unsigned short>(verts.size());
        verts.push_back({p0.x, p0.y, p0.z, normal.x, normal.y, normal.z, u0, v0});
        verts.push_back({p1.x, p1.y, p1.z, normal.x, normal.y, normal.z, u1, v0});
        verts.push_back({p2.x, p2.y, p2.z, normal.x, normal.y, normal.z, u1, v1});
        verts.push_back({p3.x, p3.y, p3.z, normal.x, normal.y, normal.z, u0, v1});

        indices.push_back(base + 0);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        indices.push_back(base + 0);
        indices.push_back(base + 2);
        indices.push_back(base + 3);
    }

    static void appendBox(
        std::vector<EMFVertex>& verts,
        std::vector<unsigned short>& indices,
        float cx, float cy, float cz,
        float hx, float hy, float hz,
        float uvScale = 14.0f
    ) {
        float x0 = cx - hx, x1 = cx + hx;
        float y0 = cy - hy, y1 = cy + hy;
        float z0 = cz - hz, z1 = cz + hz;

        float uw = (x1 - x0) * uvScale;
        float vh = (y1 - y0) * uvScale;
        float ud = (z1 - z0) * uvScale;

        // Front (+Z)
        appendQuad(verts, indices, Vec3(x0,y0,z1), Vec3(x1,y0,z1), Vec3(x1,y1,z1), Vec3(x0,y1,z1), Vec3(0,0,1), 0,0, uw,vh);
        // Back (-Z)
        appendQuad(verts, indices, Vec3(x1,y0,z0), Vec3(x0,y0,z0), Vec3(x0,y1,z0), Vec3(x1,y1,z0), Vec3(0,0,-1), 0,0, uw,vh);
        // Right (+X)
        appendQuad(verts, indices, Vec3(x1,y0,z1), Vec3(x1,y0,z0), Vec3(x1,y1,z0), Vec3(x1,y1,z1), Vec3(1,0,0), 0,0, ud,vh);
        // Left (-X)
        appendQuad(verts, indices, Vec3(x0,y0,z0), Vec3(x0,y0,z1), Vec3(x0,y1,z1), Vec3(x0,y1,z0), Vec3(-1,0,0), 0,0, ud,vh);
        // Top (+Y)
        appendQuad(verts, indices, Vec3(x0,y1,z1), Vec3(x1,y1,z1), Vec3(x1,y1,z0), Vec3(x0,y1,z0), Vec3(0,1,0), 0,0, uw,ud);
        // Bottom (-Y)
        appendQuad(verts, indices, Vec3(x0,y0,z0), Vec3(x1,y0,z0), Vec3(x1,y0,z1), Vec3(x0,y0,z1), Vec3(0,-1,0), 0,0, uw,ud);
    }

    // Ergonomic rounded-corner extruded casing with beveled front & back chamfers
    static void appendRoundedCasing(
        std::vector<EMFVertex>& verts,
        std::vector<unsigned short>& indices,
        float halfW, float halfH, float halfD,
        float cornerRadius, float bevelSize
    ) {
        const int cornerSegs = 6;
        const float halfPi = 1.57079632679f;
        struct RingPt { float x, y, nx, ny; };
        std::vector<RingPt> ring;
        ring.reserve(4 * (cornerSegs + 1));

        float ix = halfW - cornerRadius;
        float iy = halfH - cornerRadius;

        struct Corner { float cx, cy, startAng; };
        Corner corners[4] = {
            { ix,  iy, 0.0f},
            {-ix,  iy, halfPi},
            {-ix, -iy, halfPi * 2.0f},
            { ix, -iy, halfPi * 3.0f}
        };

        for (int c = 0; c < 4; ++c) {
            for (int i = 0; i <= cornerSegs; ++i) {
                float a = corners[c].startAng + (halfPi * i) / cornerSegs;
                float ca = std::cos(a);
                float sa = std::sin(a);
                // Subtle ergonomic waist taper in the lower grip section
                float rawY = corners[c].cy + sa * cornerRadius;
                float waistScale = (rawY < 0.0f) ? (1.0f - 0.06f * clampf(-rawY / halfH, 0.0f, 1.0f)) : 1.0f;
                float rawX = (corners[c].cx + ca * cornerRadius) * waistScale;
                ring.push_back({rawX, rawY, ca, sa});
            }
        }

        const size_t N = ring.size();
        const float innerScale = 1.0f - (bevelSize / halfW);
        const float innerScaleY = 1.0f - (bevelSize / halfH);
        const float zOuter = halfD;
        const float zBevel = halfD - bevelSize;

        // 1. Front flat face (+Z)
        unsigned short frontCenterIdx = static_cast<unsigned short>(verts.size());
        verts.push_back({0.0f, 0.0f, zOuter, 0.0f, 0.0f, 1.0f, 0.5f, 0.5f});
        for (size_t i = 0; i < N; ++i) {
            float fx = ring[i].x * innerScale;
            float fy = ring[i].y * innerScaleY;
            verts.push_back({fx, fy, zOuter, 0.0f, 0.0f, 1.0f, (fx / halfW) * 6.0f, (fy / halfH) * 12.0f});
        }
        for (size_t i = 0; i < N; ++i) {
            size_t next = (i + 1) % N;
            indices.push_back(frontCenterIdx);
            indices.push_back(frontCenterIdx + 1 + static_cast<unsigned short>(i));
            indices.push_back(frontCenterIdx + 1 + static_cast<unsigned short>(next));
        }

        // 2. Back flat face (-Z)
        unsigned short backCenterIdx = static_cast<unsigned short>(verts.size());
        verts.push_back({0.0f, 0.0f, -zOuter, 0.0f, 0.0f, -1.0f, 0.5f, 0.5f});
        for (size_t i = 0; i < N; ++i) {
            float bx = ring[i].x * innerScale;
            float by = ring[i].y * innerScaleY;
            verts.push_back({bx, by, -zOuter, 0.0f, 0.0f, -1.0f, (bx / halfW) * 6.0f, (by / halfH) * 12.0f});
        }
        for (size_t i = 0; i < N; ++i) {
            size_t next = (i + 1) % N;
            indices.push_back(backCenterIdx);
            indices.push_back(backCenterIdx + 1 + static_cast<unsigned short>(next));
            indices.push_back(backCenterIdx + 1 + static_cast<unsigned short>(i));
        }

        // 3. Front bevel strip + Side wall + Back bevel strip
        for (size_t i = 0; i < N; ++i) {
            size_t next = (i + 1) % N;
            const RingPt& r0 = ring[i];
            const RingPt& r1 = ring[next];

            Vec3 n0Side(r0.nx, r0.ny, 0.0f);
            Vec3 n1Side(r1.nx, r1.ny, 0.0f);
            Vec3 n0FrontBevel = Vec3(r0.nx * 0.707f, r0.ny * 0.707f, 0.707f).normalized();
            Vec3 n1FrontBevel = Vec3(r1.nx * 0.707f, r1.ny * 0.707f, 0.707f).normalized();
            Vec3 n0BackBevel  = Vec3(r0.nx * 0.707f, r0.ny * 0.707f, -0.707f).normalized();
            Vec3 n1BackBevel  = Vec3(r1.nx * 0.707f, r1.ny * 0.707f, -0.707f).normalized();

            float u0 = static_cast<float>(i) / static_cast<float>(N) * 8.0f;
            float u1 = static_cast<float>(i + 1) / static_cast<float>(N) * 8.0f;

            // Front bevel quad
            unsigned short fb = static_cast<unsigned short>(verts.size());
            verts.push_back({r0.x, r0.y, zBevel, n0FrontBevel.x, n0FrontBevel.y, n0FrontBevel.z, u0, 0.2f});
            verts.push_back({r1.x, r1.y, zBevel, n1FrontBevel.x, n1FrontBevel.y, n1FrontBevel.z, u1, 0.2f});
            verts.push_back({r1.x * innerScale, r1.y * innerScaleY, zOuter, n1FrontBevel.x, n1FrontBevel.y, n1FrontBevel.z, u1, 0.0f});
            verts.push_back({r0.x * innerScale, r0.y * innerScaleY, zOuter, n0FrontBevel.x, n0FrontBevel.y, n0FrontBevel.z, u0, 0.0f});
            indices.push_back(fb + 0); indices.push_back(fb + 1); indices.push_back(fb + 2);
            indices.push_back(fb + 0); indices.push_back(fb + 2); indices.push_back(fb + 3);

            // Side wall quad
            unsigned short sw = static_cast<unsigned short>(verts.size());
            verts.push_back({r0.x, r0.y, -zBevel, n0Side.x, n0Side.y, 0.0f, u0, 1.0f});
            verts.push_back({r1.x, r1.y, -zBevel, n1Side.x, n1Side.y, 0.0f, u1, 1.0f});
            verts.push_back({r1.x, r1.y,  zBevel, n1Side.x, n1Side.y, 0.0f, u1, 0.2f});
            verts.push_back({r0.x, r0.y,  zBevel, n0Side.x, n0Side.y, 0.0f, u0, 0.2f});
            indices.push_back(sw + 0); indices.push_back(sw + 1); indices.push_back(sw + 2);
            indices.push_back(sw + 0); indices.push_back(sw + 2); indices.push_back(sw + 3);

            // Back bevel quad
            unsigned short bb = static_cast<unsigned short>(verts.size());
            verts.push_back({r0.x * innerScale, r0.y * innerScaleY, -zOuter, n0BackBevel.x, n0BackBevel.y, n0BackBevel.z, u0, 1.2f});
            verts.push_back({r1.x * innerScale, r1.y * innerScaleY, -zOuter, n1BackBevel.x, n1BackBevel.y, n1BackBevel.z, u1, 1.2f});
            verts.push_back({r1.x, r1.y, -zBevel, n1BackBevel.x, n1BackBevel.y, n1BackBevel.z, u1, 1.0f});
            verts.push_back({r0.x, r0.y, -zBevel, n0BackBevel.x, n0BackBevel.y, n0BackBevel.z, u0, 1.0f});
            indices.push_back(bb + 0); indices.push_back(bb + 1); indices.push_back(bb + 2);
            indices.push_back(bb + 0); indices.push_back(bb + 2); indices.push_back(bb + 3);
        }
    }

    // Cylinder along Y axis
    static void appendCylinderY(
        std::vector<EMFVertex>& verts,
        std::vector<unsigned short>& indices,
        float cx, float cz,
        float yBottom, float yTop,
        float rBottom, float rTop,
        int segments
    ) {
        const float twoPi = 6.28318530718f;
        float dy = yTop - yBottom;
        float dr = rBottom - rTop;
        float slopeLen = std::sqrt(dy * dy + dr * dr);
        float ny = (slopeLen > 0.00001f) ? (dr / slopeLen) : 0.0f;
        float nr = (slopeLen > 0.00001f) ? (dy / slopeLen) : 1.0f;

        unsigned short startVert = static_cast<unsigned short>(verts.size());
        for (int i = 0; i <= segments; ++i) {
            float u = static_cast<float>(i) / static_cast<float>(segments);
            float a = u * twoPi;
            float ca = std::cos(a);
            float sa = std::sin(a);
            Vec3 n(ca * nr, ny, sa * nr);
            n = n.normalized();

            verts.push_back({cx + ca * rBottom, yBottom, cz + sa * rBottom, n.x, n.y, n.z, u * 2.0f, 0.0f});
            verts.push_back({cx + ca * rTop,    yTop,    cz + sa * rTop,    n.x, n.y, n.z, u * 2.0f, 2.0f});
        }

        for (int i = 0; i < segments; ++i) {
            unsigned short b0 = startVert + static_cast<unsigned short>(i * 2);
            unsigned short t0 = b0 + 1;
            unsigned short b1 = b0 + 2;
            unsigned short t1 = b0 + 3;

            indices.push_back(b0); indices.push_back(b1); indices.push_back(t1);
            indices.push_back(b0); indices.push_back(t1); indices.push_back(t0);
        }

        // Top cap
        unsigned short topCenter = static_cast<unsigned short>(verts.size());
        verts.push_back({cx, yTop, cz, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f});
        for (int i = 0; i <= segments; ++i) {
            float a = (twoPi * i) / segments;
            verts.push_back({cx + std::cos(a) * rTop, yTop, cz + std::sin(a) * rTop, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f});
        }
        for (int i = 0; i < segments; ++i) {
            indices.push_back(topCenter);
            indices.push_back(topCenter + 1 + static_cast<unsigned short>(i));
            indices.push_back(topCenter + 2 + static_cast<unsigned short>(i));
        }
    }

    // Hemisphere / dome oriented along +Z (for individual LED lenses and screw heads)
    static void appendDomeZ(
        std::vector<EMFVertex>& verts,
        std::vector<unsigned short>& indices,
        float cx, float cy, float cz,
        float radius, float heightZ,
        int slices, int stacks
    ) {
        const float twoPi = 6.28318530718f;
        const float halfPi = 1.57079632679f;
        unsigned short base = static_cast<unsigned short>(verts.size());

        for (int st = 0; st <= stacks; ++st) {
            float phi = (halfPi * st) / stacks; // 0 at base equator, pi/2 at tip
            float cosP = std::cos(phi);
            float sinP = std::sin(phi);

            for (int sl = 0; sl <= slices; ++sl) {
                float theta = (twoPi * sl) / slices;
                float cosT = std::cos(theta);
                float sinT = std::sin(theta);

                float px = cx + radius * cosP * cosT;
                float py = cy + radius * cosP * sinT;
                float pz = cz + heightZ * sinP;

                Vec3 n(cosP * cosT / radius, cosP * sinT / radius, sinP / heightZ);
                n = n.normalized();

                verts.push_back({px, py, pz, n.x, n.y, n.z, 0.5f + 0.5f * cosP * cosT, 0.5f + 0.5f * cosP * sinT});
            }
        }

        int stride = slices + 1;
        for (int st = 0; st < stacks; ++st) {
            for (int sl = 0; sl < slices; ++sl) {
                unsigned short i0 = base + static_cast<unsigned short>(st * stride + sl);
                unsigned short i1 = i0 + 1;
                unsigned short i2 = i0 + static_cast<unsigned short>(stride);
                unsigned short i3 = i2 + 1;

                indices.push_back(i0); indices.push_back(i1); indices.push_back(i3);
                indices.push_back(i0); indices.push_back(i3); indices.push_back(i2);
            }
        }
    }

    // Hollow cylindrical bezel ring oriented along +Z (surrounds each individual LED)
    static void appendRingZ(
        std::vector<EMFVertex>& verts,
        std::vector<unsigned short>& indices,
        float cx, float cy, float zBack, float zFront,
        float innerR, float outerR,
        int segments
    ) {
        const float twoPi = 6.28318530718f;
        for (int i = 0; i < segments; ++i) {
            float a0 = (twoPi * i) / segments;
            float a1 = (twoPi * (i + 1)) / segments;
            float c0 = std::cos(a0), s0 = std::sin(a0);
            float c1 = std::cos(a1), s1 = std::sin(a1);

            Vec3 in0(cx + c0 * innerR, cy + s0 * innerR, zFront);
            Vec3 in1(cx + c1 * innerR, cy + s1 * innerR, zFront);
            Vec3 out0(cx + c0 * outerR, cy + s0 * outerR, zFront);
            Vec3 out1(cx + c1 * outerR, cy + s1 * outerR, zFront);

            // Front rim (+Z)
            appendQuad(verts, indices, out0, out1, in1, in0, Vec3(0, 0, 1), 0, 0, 1, 1);

            // Outer cylindrical wall
            Vec3 outB0(cx + c0 * outerR, cy + s0 * outerR, zBack);
            Vec3 outB1(cx + c1 * outerR, cy + s1 * outerR, zBack);
            Vec3 nOut = Vec3((c0 + c1) * 0.5f, (s0 + s1) * 0.5f, 0.0f).normalized();
            appendQuad(verts, indices, outB0, outB1, out1, out0, nOut, 0, 0, 1, 1);
        }
    }

    void beginSubMesh(std::vector<unsigned short>& indices, EMFMaterialType mat, int ledIndex = -1) {
        EMFSubMesh sm;
        sm.material = mat;
        sm.indexOffset = static_cast<GLsizei>(indices.size());
        sm.indexCount = 0;
        sm.ledIndex = ledIndex;
        subMeshes.push_back(sm);
    }

    void endSubMesh(const std::vector<unsigned short>& indices) {
        if (subMeshes.empty()) return;
        EMFSubMesh& sm = subMeshes.back();
        sm.indexCount = static_cast<GLsizei>(indices.size()) - sm.indexOffset;
    }

public:
    bool initialize() {
        std::vector<EMFVertex> verts;
        std::vector<unsigned short> indices;
        verts.reserve(3200);
        indices.reserve(6400);
        subMeshes.clear();

        const float halfW = 0.042f;
        const float halfH = 0.088f;
        const float halfD = 0.017f;

        // ------------------------------------------------------------
        // 1. MAIN ERGONOMIC HOUSING + RAISED FRONT PERIMETER BEZEL + GRIP RIBS
        // ------------------------------------------------------------
        beginSubMesh(indices, EMFMaterialType::MattePlastic);
        appendRoundedCasing(verts, indices, halfW, halfH, halfD, 0.011f, 0.0032f);

        // Raised perimeter guard rails framing the front face (protects screen & LEDs)
        appendBox(verts, indices, -0.0365f,  0.004f, halfD + 0.0014f, 0.0025f, 0.076f, 0.0014f);
        appendBox(verts, indices,  0.0365f,  0.004f, halfD + 0.0014f, 0.0025f, 0.076f, 0.0014f);
        appendBox(verts, indices,  0.0000f,  0.0785f, halfD + 0.0014f, 0.034f, 0.0025f, 0.0014f);
        appendBox(verts, indices,  0.0000f, -0.0705f, halfD + 0.0014f, 0.034f, 0.0025f, 0.0014f);

        // Horizontal tactile grip grooves/ribs on lower front grip & back battery door
        for (int g = 0; g < 4; ++g) {
            float gy = -0.044f - g * 0.0062f;
            appendBox(verts, indices, 0.0f, gy, halfD + 0.0008f, 0.024f, 0.0012f, 0.0008f);
            appendBox(verts, indices, 0.0f, gy, -halfD - 0.0008f, 0.025f, 0.0012f, 0.0008f);
        }
        // Battery compartment seam frame on rear housing
        appendBox(verts, indices, 0.0f, -0.022f, -halfD - 0.0006f, 0.027f, 0.038f, 0.0006f);
        endSubMesh(indices);

        // ------------------------------------------------------------
        // 2. GLOSS DARK TRIM: SCREEN FRAME, LED HOUSINGS & RECESSED BUTTONS
        // ------------------------------------------------------------
        beginSubMesh(indices, EMFMaterialType::GlossPlastic);
        // Raised bezel surrounding LCD display (y = +0.010 to +0.056)
        appendBox(verts, indices,  0.000f,  0.055f, halfD + 0.0012f, 0.030f, 0.0022f, 0.0012f);
        appendBox(verts, indices,  0.000f,  0.009f, halfD + 0.0012f, 0.030f, 0.0022f, 0.0012f);
        appendBox(verts, indices, -0.028f,  0.032f, halfD + 0.0012f, 0.0022f, 0.021f, 0.0012f);
        appendBox(verts, indices,  0.028f,  0.032f, halfD + 0.0012f, 0.0022f, 0.021f, 0.0012f);

        // LED bay recessed dark strip (y = +0.066)
        appendBox(verts, indices, 0.0f, 0.066f, halfD + 0.0006f, 0.030f, 0.0055f, 0.0006f);

        // 5 individual LED physical cylindrical housings
        const float ledXs[5] = {-0.022f, -0.011f, 0.000f, 0.011f, 0.022f};
        const float ledY = 0.066f;
        for (int i = 0; i < 5; ++i) {
            appendRingZ(verts, indices, ledXs[i], ledY, halfD + 0.0008f, halfD + 0.0024f, 0.0028f, 0.0040f, 14);
        }

        // Control button wells & tactile recessed buttons (power, audio/mute, mode)
        const float btnXs[3] = {-0.017f, 0.000f, 0.017f};
        const float btnY = -0.015f;
        for (int b = 0; b < 3; ++b) {
            // Outer button bezel collar
            appendBox(verts, indices, btnXs[b], btnY, halfD + 0.0009f, 0.0062f, 0.0048f, 0.0009f);
            // Inner recessed tactile keycap
            appendBox(verts, indices, btnXs[b], btnY, halfD + 0.0015f, 0.0044f, 0.0032f, 0.0007f);
        }
        endSubMesh(indices);

        // ------------------------------------------------------------
        // 3. KNURLED RUBBER SIDE GRIPS & TOP PROTECTIVE BUMPER
        // ------------------------------------------------------------
        beginSubMesh(indices, EMFMaterialType::RubberGrip);
        // Left & right contoured side grip pads
        appendBox(verts, indices, -halfW - 0.0009f, -0.016f, 0.0f, 0.0013f, 0.044f, 0.0115f, 22.0f);
        appendBox(verts, indices,  halfW + 0.0009f, -0.016f, 0.0f, 0.0013f, 0.044f, 0.0115f, 22.0f);
        // Side grip raised ridges
        for (int r = 0; r < 6; ++r) {
            float ry = -0.048f + r * 0.0125f;
            appendBox(verts, indices, -halfW - 0.0020f, ry, 0.0f, 0.0006f, 0.0022f, 0.0095f, 22.0f);
            appendBox(verts, indices,  halfW + 0.0020f, ry, 0.0f, 0.0006f, 0.0022f, 0.0095f, 22.0f);
        }
        // Top rubberized antenna collar boot
        appendCylinderY(verts, indices, 0.022f, -0.002f, halfH - 0.001f, halfH + 0.007f, 0.0078f, 0.0066f, 16);
        endSubMesh(indices);

        // ------------------------------------------------------------
        // 4. BRUSHED METALLIC ANTENNA ASSEMBLY & CORNER SCREWS
        // ------------------------------------------------------------
        beginSubMesh(indices, EMFMaterialType::BrushedMetal);
        const float antX = 0.022f;
        const float antZ = -0.002f;
        // Knurled metal base ferrule
        appendCylinderY(verts, indices, antX, antZ, halfH + 0.007f, halfH + 0.015f, 0.0058f, 0.0052f, 16);
        // Lower thick telescopic segment
        appendCylinderY(verts, indices, antX, antZ, halfH + 0.015f, halfH + 0.048f, 0.0036f, 0.0030f, 14);
        // Middle tapered telescopic segment
        appendCylinderY(verts, indices, antX, antZ, halfH + 0.048f, halfH + 0.082f, 0.0026f, 0.0021f, 14);
        // Upper slender sensor probe rod
        appendCylinderY(verts, indices, antX, antZ, halfH + 0.082f, halfH + 0.114f, 0.0018f, 0.0014f, 12);
        // Rounded metallic tip cap
        appendCylinderY(verts, indices, antX, antZ, halfH + 0.114f, halfH + 0.119f, 0.0024f, 0.0016f, 12);

        // 4 corner recessed machine screws on front casing
        const float screwCoords[4][2] = {
            {-0.0315f,  0.0735f},
            { 0.0315f,  0.0735f},
            {-0.0315f, -0.0655f},
            { 0.0315f, -0.0655f}
        };
        for (int s = 0; s < 4; ++s) {
            appendDomeZ(verts, indices, screwCoords[s][0], screwCoords[s][1], halfD + 0.0003f, 0.0021f, 0.0007f, 10, 3);
        }
        endSubMesh(indices);

        // ------------------------------------------------------------
        // 5. BACKLIT LCD SCREEN PANEL (UV-mapped 0..1 for procedural LCD texture)
        // ------------------------------------------------------------
        beginSubMesh(indices, EMFMaterialType::LcdScreen);
        appendQuad(
            verts, indices,
            Vec3(-0.0258f, 0.0112f, halfD + 0.0007f),
            Vec3( 0.0258f, 0.0112f, halfD + 0.0007f),
            Vec3( 0.0258f, 0.0528f, halfD + 0.0007f),
            Vec3(-0.0258f, 0.0528f, halfD + 0.0007f),
            Vec3(0.0f, 0.0f, 1.0f),
            0.0f, 1.0f, 1.0f, 0.0f
        );
        endSubMesh(indices);

        // ------------------------------------------------------------
        // 6. FIVE INDIVIDUAL LED DOME LENSES (Sub-meshes with ledIndex 0..4)
        // ------------------------------------------------------------
        for (int i = 0; i < 5; ++i) {
            beginSubMesh(indices, EMFMaterialType::LedLens, i);
            appendDomeZ(verts, indices, ledXs[i], ledY, halfD + 0.0014f, 0.0027f, 0.0022f, 12, 4);
            endSubMesh(indices);
        }

        // ------------------------------------------------------------
        // 7. TRANSPARENT PROTECTIVE GLASS DISPLAY COVER
        // ------------------------------------------------------------
        beginSubMesh(indices, EMFMaterialType::GlassCover);
        appendQuad(
            verts, indices,
            Vec3(-0.0262f, 0.0110f, halfD + 0.0021f),
            Vec3( 0.0262f, 0.0110f, halfD + 0.0021f),
            Vec3( 0.0262f, 0.0530f, halfD + 0.0021f),
            Vec3(-0.0262f, 0.0530f, halfD + 0.0021f),
            Vec3(0.0f, 0.0f, 1.0f),
            0.0f, 0.0f, 1.0f, 1.0f
        );
        endSubMesh(indices);

        // Upload static opaque/glass body buffers and bind VAO state once
        bodyVao = gles::createVertexArray();
        vbo = gles::createBuffer(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(verts.size() * sizeof(EMFVertex)),
            verts.data(),
            GL_STATIC_DRAW
        );
        ibo = gles::createBuffer(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned short)),
            indices.data(),
            GL_STATIC_DRAW
        );

        if (bodyVao && vbo && ibo) {
            glBindVertexArray(bodyVao);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(EMFVertex), reinterpret_cast<const void*>(0));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(EMFVertex), reinterpret_cast<const void*>(3 * sizeof(float)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(EMFVertex), reinterpret_cast<const void*>(6 * sizeof(float)));
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
            glBindVertexArray(0);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        }

        // ------------------------------------------------------------
        // 8. LAYERED ADDITIVE LED GLOW HALOS (2 depth-offset quads per LED)
        // ------------------------------------------------------------
        std::vector<EMFGlowVertex> glowVerts;
        std::vector<unsigned short> glowIndices;
        glowVerts.reserve(5 * 8);
        glowIndices.reserve(5 * 12);

        for (int i = 0; i < 5; ++i) {
            ledGlowIndexOffset[i] = static_cast<GLsizei>(glowIndices.size());

            // Inner intense core halo + wider soft atmospheric aura
            const float radii[2] = {0.0068f, 0.0135f};
            const float zOffsets[2] = {halfD + 0.0038f, halfD + 0.0044f};

            for (int layer = 0; layer < 2; ++layer) {
                float r = radii[layer];
                float z = zOffsets[layer];
                unsigned short b = static_cast<unsigned short>(glowVerts.size());

                glowVerts.push_back({ledXs[i] - r, ledY - r, z, 0.0f, 0.0f});
                glowVerts.push_back({ledXs[i] + r, ledY - r, z, 1.0f, 0.0f});
                glowVerts.push_back({ledXs[i] + r, ledY + r, z, 1.0f, 1.0f});
                glowVerts.push_back({ledXs[i] - r, ledY + r, z, 0.0f, 1.0f});

                glowIndices.push_back(b + 0); glowIndices.push_back(b + 1); glowIndices.push_back(b + 2);
                glowIndices.push_back(b + 0); glowIndices.push_back(b + 2); glowIndices.push_back(b + 3);
            }

            ledGlowIndexCount[i] = static_cast<GLsizei>(glowIndices.size()) - ledGlowIndexOffset[i];
        }

        glowVao = gles::createVertexArray();
        glowVbo = gles::createBuffer(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(glowVerts.size() * sizeof(EMFGlowVertex)),
            glowVerts.data(),
            GL_STATIC_DRAW
        );
        glowIbo = gles::createBuffer(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(glowIndices.size() * sizeof(unsigned short)),
            glowIndices.data(),
            GL_STATIC_DRAW
        );

        if (glowVao && glowVbo && glowIbo) {
            glBindVertexArray(glowVao);
            glBindBuffer(GL_ARRAY_BUFFER, glowVbo);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(EMFGlowVertex), reinterpret_cast<const void*>(0));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(EMFGlowVertex), reinterpret_cast<const void*>(3 * sizeof(float)));
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glowIbo);
            glBindVertexArray(0);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        }

        return bodyVao != 0 && vbo != 0 && ibo != 0 && glowVao != 0 && glowVbo != 0 && glowIbo != 0;
    }

    void render(
        const EMFMaterialLibrary& materials,
        const Mat4& mvp,
        const Mat4& model,
        const Vec3& cameraPos,
        const Vec3& lightDir,
        const Vec3& lightColor,
        const Vec3& ambientColor,
        const float ledBrightness[5]
    ) const {
        if (!vbo || !ibo) return;

        // Distinct physical LED colors:
        // LED 0: Green, LED 1: Green, LED 2: Yellow, LED 3: Orange, LED 4: Red
        const Vec3 ledColors[5] = {
            Vec3(0.12f, 0.96f, 0.28f),
            Vec3(0.22f, 0.96f, 0.20f),
            Vec3(1.00f, 0.86f, 0.10f),
            Vec3(1.00f, 0.45f, 0.06f),
            Vec3(1.00f, 0.10f, 0.10f)
        };

        materials.beginBodyPass(mvp, model, cameraPos, lightDir, lightColor, ambientColor);

        glBindVertexArray(bodyVao);

        // Pass 1: Opaque body, grips, metallic antenna, LCD, and LED dome lenses
        for (size_t i = 0; i < subMeshes.size(); ++i) {
            const EMFSubMesh& sm = subMeshes[i];
            if (sm.material == EMFMaterialType::GlassCover) continue;

            if (sm.ledIndex >= 0 && sm.ledIndex < 5) {
                float glow = ledBrightness[sm.ledIndex];
                materials.bindMaterial(sm.material, ledColors[sm.ledIndex], glow * 1.15f);
            } else if (sm.material == EMFMaterialType::LcdScreen) {
                // Subtle cyan-teal LCD backlight glow
                materials.bindMaterial(sm.material, Vec3(0.14f, 0.46f, 0.54f), 0.35f);
            } else {
                materials.bindMaterial(sm.material);
            }

            glDrawElements(
                GL_TRIANGLES,
                sm.indexCount,
                GL_UNSIGNED_SHORT,
                reinterpret_cast<const void*>(static_cast<uintptr_t>(sm.indexOffset) * sizeof(unsigned short))
            );
        }

        // Pass 2: Transparent protective glass cover over LCD
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        for (size_t i = 0; i < subMeshes.size(); ++i) {
            const EMFSubMesh& sm = subMeshes[i];
            if (sm.material != EMFMaterialType::GlassCover) continue;

            materials.bindMaterial(sm.material);
            glDrawElements(
                GL_TRIANGLES,
                sm.indexCount,
                GL_UNSIGNED_SHORT,
                reinterpret_cast<const void*>(static_cast<uintptr_t>(sm.indexOffset) * sizeof(unsigned short))
            );
        }

        glBindVertexArray(0);

        // Pass 3: Additive volumetric-style LED glow halos for active LEDs
        bool anyLedActive = false;
        for (int i = 0; i < 5; ++i) {
            if (ledBrightness[i] > 0.01f) {
                anyLedActive = true;
                break;
            }
        }

        if (anyLedActive && glowVao) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending
            materials.beginGlowPass(mvp);

            glBindVertexArray(glowVao);

            for (int i = 0; i < 5; ++i) {
                float b = ledBrightness[i];
                if (b <= 0.01f) continue;

                float boost = 0.55f + 0.35f * b + 0.06f * static_cast<float>(i);
                materials.setGlowColor(ledColors[i], clampf(b * boost, 0.0f, 1.0f));
                glDrawElements(
                    GL_TRIANGLES,
                    ledGlowIndexCount[i],
                    GL_UNSIGNED_SHORT,
                    reinterpret_cast<const void*>(static_cast<uintptr_t>(ledGlowIndexOffset[i]) * sizeof(unsigned short))
                );
            }

            glBindVertexArray(0);
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void shutdown() {
        subMeshes.clear();
        gles::deleteVertexArray(bodyVao);
        gles::deleteBuffer(vbo);
        gles::deleteBuffer(ibo);
        gles::deleteVertexArray(glowVao);
        gles::deleteBuffer(glowVbo);
        gles::deleteBuffer(glowIbo);
    }
};

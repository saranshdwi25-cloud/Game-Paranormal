#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include "../../graphics/openGLES.h"
#include "../../graphics/math3d.h"
#include "ir_thermometer_material.h"

struct IRVertex {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
};

struct IRSubMesh {
    IRMaterialType material = IRMaterialType::IndustrialOrange;
    GLsizei indexOffset = 0;
    GLsizei indexCount = 0;
};

class IRThermometerBodyMesh {
private:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ibo = 0;
    std::vector<IRSubMesh> subMeshes;

    static void appendQuad(
        std::vector<IRVertex>& verts,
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
        std::vector<IRVertex>& verts,
        std::vector<unsigned short>& indices,
        float cx, float cy, float cz,
        float hx, float hy, float hz,
        float uvScale = 16.0f
    ) {
        float x0 = cx - hx, x1 = cx + hx;
        float y0 = cy - hy, y1 = cy + hy;
        float z0 = cz - hz, z1 = cz + hz;

        float uw = (x1 - x0) * uvScale;
        float vh = (y1 - y0) * uvScale;
        float ud = (z1 - z0) * uvScale;

        appendQuad(verts, indices, Vec3(x0,y0,z1), Vec3(x1,y0,z1), Vec3(x1,y1,z1), Vec3(x0,y1,z1), Vec3(0,0,1), 0,0, uw,vh);
        appendQuad(verts, indices, Vec3(x1,y0,z0), Vec3(x0,y0,z0), Vec3(x0,y1,z0), Vec3(x1,y1,z0), Vec3(0,0,-1), 0,0, uw,vh);
        appendQuad(verts, indices, Vec3(x1,y0,z1), Vec3(x1,y0,z0), Vec3(x1,y1,z0), Vec3(x1,y1,z1), Vec3(1,0,0), 0,0, ud,vh);
        appendQuad(verts, indices, Vec3(x0,y0,z0), Vec3(x0,y0,z1), Vec3(x0,y1,z1), Vec3(x0,y1,z0), Vec3(-1,0,0), 0,0, ud,vh);
        appendQuad(verts, indices, Vec3(x0,y1,z1), Vec3(x1,y1,z1), Vec3(x1,y1,z0), Vec3(x0,y1,z0), Vec3(0,1,0), 0,0, uw,ud);
        appendQuad(verts, indices, Vec3(x0,y0,z0), Vec3(x1,y0,z0), Vec3(x1,y0,z1), Vec3(x0,y0,z1), Vec3(0,-1,0), 0,0, uw,ud);
    }

    // Tilted box in YZ plane (rotated around X by pitchRad) for angled ergonomic pistol grip & rear LCD hood
    static void appendTiltedBoxX(
        std::vector<IRVertex>& verts,
        std::vector<unsigned short>& indices,
        float cx, float cy, float cz,
        float hx, float hy, float hz,
        float pitchRad,
        float uvScale = 16.0f
    ) {
        float c = std::cos(pitchRad);
        float s = std::sin(pitchRad);

        auto xform = [&](float lx, float ly, float lz) -> Vec3 {
            return Vec3(
                cx + lx,
                cy + ly * c - lz * s,
                cz + ly * s + lz * c
            );
        };
        auto xformDir = [&](float lx, float ly, float lz) -> Vec3 {
            return Vec3(
                lx,
                ly * c - lz * s,
                ly * s + lz * c
            ).normalized();
        };

        float uw = hx * 2.0f * uvScale;
        float vh = hy * 2.0f * uvScale;
        float ud = hz * 2.0f * uvScale;

        appendQuad(verts, indices, xform(-hx,-hy,hz), xform(hx,-hy,hz), xform(hx,hy,hz), xform(-hx,hy,hz), xformDir(0,0,1), 0,0, uw,vh);
        appendQuad(verts, indices, xform(hx,-hy,-hz), xform(-hx,-hy,-hz), xform(-hx,hy,-hz), xform(hx,hy,-hz), xformDir(0,0,-1), 0,0, uw,vh);
        appendQuad(verts, indices, xform(hx,-hy,hz), xform(hx,-hy,-hz), xform(hx,hy,-hz), xform(hx,hy,hz), xformDir(1,0,0), 0,0, ud,vh);
        appendQuad(verts, indices, xform(-hx,-hy,-hz), xform(-hx,-hy,hz), xform(-hx,hy,hz), xform(-hx,hy,-hz), xformDir(-1,0,0), 0,0, ud,vh);
        appendQuad(verts, indices, xform(-hx,hy,hz), xform(hx,hy,hz), xform(hx,hy,-hz), xform(-hx,hy,-hz), xformDir(0,1,0), 0,0, uw,ud);
        appendQuad(verts, indices, xform(-hx,-hy,-hz), xform(hx,-hy,-hz), xform(hx,-hy,hz), xform(-hx,-hy,hz), xformDir(0,-1,0), 0,0, uw,ud);
    }

    // Cylinder oriented along Z axis (for front sensor barrel & infrared lens)
    static void appendCylinderZ(
        std::vector<IRVertex>& verts,
        std::vector<unsigned short>& indices,
        float cx, float cy,
        float zBack, float zFront,
        float rBack, float rFront,
        int segments
    ) {
        const float twoPi = 6.28318530718f;
        float dz = zFront - zBack;
        float dr = rBack - rFront;
        float slopeLen = std::sqrt(dz * dz + dr * dr);
        float nz = (slopeLen > 0.00001f) ? (dr / slopeLen) : 0.0f;
        float nr = (slopeLen > 0.00001f) ? (dz / slopeLen) : 1.0f;

        unsigned short startVert = static_cast<unsigned short>(verts.size());
        for (int i = 0; i <= segments; ++i) {
            float u = static_cast<float>(i) / static_cast<float>(segments);
            float a = u * twoPi;
            float ca = std::cos(a);
            float sa = std::sin(a);
            Vec3 n = Vec3(ca * nr, sa * nr, nz).normalized();

            verts.push_back({cx + ca * rBack,  cy + sa * rBack,  zBack,  n.x, n.y, n.z, u * 2.0f, 0.0f});
            verts.push_back({cx + ca * rFront, cy + sa * rFront, zFront, n.x, n.y, n.z, u * 2.0f, 2.0f});
        }

        for (int i = 0; i < segments; ++i) {
            unsigned short b0 = startVert + static_cast<unsigned short>(i * 2);
            unsigned short t0 = b0 + 1;
            unsigned short b1 = b0 + 2;
            unsigned short t1 = b0 + 3;

            indices.push_back(b0); indices.push_back(t1); indices.push_back(b1);
            indices.push_back(b0); indices.push_back(t0); indices.push_back(t1);
        }

        // Front circular cap (-Z direction when zFront < zBack)
        float capNz = (zFront < zBack) ? -1.0f : 1.0f;
        unsigned short capCenter = static_cast<unsigned short>(verts.size());
        verts.push_back({cx, cy, zFront, 0.0f, 0.0f, capNz, 0.5f, 0.5f});
        for (int i = 0; i <= segments; ++i) {
            float a = (twoPi * i) / segments;
            float ca = std::cos(a);
            float sa = std::sin(a);
            verts.push_back({cx + ca * rFront, cy + sa * rFront, zFront, 0.0f, 0.0f, capNz, 0.5f + 0.5f * ca, 0.5f + 0.5f * sa});
        }
        for (int i = 0; i < segments; ++i) {
            if (capNz < 0.0f) {
                indices.push_back(capCenter);
                indices.push_back(capCenter + 1 + static_cast<unsigned short>(i));
                indices.push_back(capCenter + 2 + static_cast<unsigned short>(i));
            } else {
                indices.push_back(capCenter);
                indices.push_back(capCenter + 2 + static_cast<unsigned short>(i));
                indices.push_back(capCenter + 1 + static_cast<unsigned short>(i));
            }
        }
    }

    void beginSubMesh(std::vector<unsigned short>& indices, IRMaterialType mat) {
        IRSubMesh sm;
        sm.material = mat;
        sm.indexOffset = static_cast<GLsizei>(indices.size());
        sm.indexCount = 0;
        subMeshes.push_back(sm);
    }

    void endSubMesh(const std::vector<unsigned short>& indices) {
        if (subMeshes.empty()) return;
        subMeshes.back().indexCount = static_cast<GLsizei>(indices.size()) - subMeshes.back().indexOffset;
    }

public:
    bool initialize() {
        std::vector<IRVertex> verts;
        std::vector<unsigned short> indices;
        verts.reserve(2400);
        indices.reserve(4800);
        subMeshes.clear();

        // ------------------------------------------------------------------
        // 1. INDUSTRIAL ORANGE UPPER HOUSING (~0.20m long along Z: -0.10 to +0.10)
        // ------------------------------------------------------------------
        beginSubMesh(indices, IRMaterialType::IndustrialOrange);

        // Main upper barrel core (X: +-0.036, Y: [0.00, +0.072], Z: [-0.095, +0.068])
        appendBox(verts, indices, 0.0f, 0.036f, -0.014f, 0.036f, 0.034f, 0.082f, 16.0f);
        // Chamfered top crown ridge along upper housing
        appendBox(verts, indices, 0.0f, 0.073f, -0.012f, 0.028f, 0.005f, 0.078f, 16.0f);
        // Side flared cheek guards
        appendBox(verts, indices, -0.038f, 0.038f,  0.008f, 0.003f, 0.024f, 0.056f, 16.0f);
        appendBox(verts, indices,  0.038f, 0.038f,  0.008f, 0.003f, 0.024f, 0.056f, 16.0f);

        // Rear angled LCD display hood & raised bezel surround (facing player at +Z)
        // Tilted slightly upward (-0.28 rad around X) so LCD faces player's eye naturally
        const float lcdTilt = -0.26f;
        const float lcdCenterY = 0.044f;
        const float lcdCenterZ = 0.076f;
        // Hood body
        appendTiltedBoxX(verts, indices, 0.0f, lcdCenterY, lcdCenterZ - 0.008f, 0.039f, 0.035f, 0.014f, lcdTilt, 16.0f);
        // Raised protective LCD frame bars (top, bottom, left, right)
        appendTiltedBoxX(verts, indices,  0.000f, lcdCenterY + 0.031f, lcdCenterZ + 0.005f, 0.038f, 0.004f, 0.004f, lcdTilt, 18.0f);
        appendTiltedBoxX(verts, indices,  0.000f, lcdCenterY - 0.031f, lcdCenterZ + 0.005f, 0.038f, 0.004f, 0.004f, lcdTilt, 18.0f);
        appendTiltedBoxX(verts, indices, -0.034f, lcdCenterY,          lcdCenterZ + 0.005f, 0.004f, 0.028f, 0.004f, lcdTilt, 18.0f);
        appendTiltedBoxX(verts, indices,  0.034f, lcdCenterY,          lcdCenterZ + 0.005f, 0.004f, 0.028f, 0.004f, lcdTilt, 18.0f);

        // Lower rear control panel collar below LCD
        appendTiltedBoxX(verts, indices, 0.0f, 0.005f, 0.068f, 0.031f, 0.012f, 0.010f, lcdTilt, 16.0f);

        endSubMesh(indices);

        // ------------------------------------------------------------------
        // 2. DARK CHARCOAL RUBBERIZED PISTOL GRIP & FRONT SENSOR SHROUD
        // ------------------------------------------------------------------
        beginSubMesh(indices, IRMaterialType::CharcoalRubber);

        // Ergonomic angled pistol grip (~0.13m long, ~0.044m thick, angled back +0.34 rad)
        const float gripAngle = 0.34f;
        appendTiltedBoxX(verts, indices, 0.0f, -0.056f, 0.028f, 0.022f, 0.062f, 0.025f, gripAngle, 22.0f);

        // Molded finger-contour ribs along front edge of pistol grip
        for (int f = 0; f < 4; ++f) {
            float fy = -0.024f - static_cast<float>(f) * 0.022f;
            float fz =  0.002f + static_cast<float>(f) * 0.0075f;
            appendTiltedBoxX(verts, indices, 0.0f, fy, fz, 0.019f, 0.0045f, 0.005f, gripAngle, 24.0f);
        }

        // Flared rubberized base heel cap at bottom of pistol grip
        appendTiltedBoxX(verts, indices, 0.0f, -0.116f, 0.048f, 0.025f, 0.008f, 0.029f, gripAngle, 20.0f);

        // Dark charcoal front sensor nose cowling (Z: -0.095 to -0.114)
        appendBox(verts, indices, 0.0f, 0.036f, -0.102f, 0.033f, 0.031f, 0.010f, 18.0f);
        // Circular optical sensor barrel shroud (~0.038m outer diameter)
        appendCylinderZ(verts, indices, 0.0f, 0.034f, -0.108f, -0.120f, 0.021f, 0.019f, 20);

        // Trigger guard loop underneath front barrel
        appendBox(verts, indices, 0.0f, -0.028f, -0.024f, 0.008f, 0.004f, 0.024f, 20.0f);
        appendBox(verts, indices, 0.0f, -0.012f, -0.046f, 0.008f, 0.018f, 0.004f, 20.0f);

        // Molded dark side seam trim strips along upper housing
        appendBox(verts, indices, -0.037f, 0.012f, -0.014f, 0.0015f, 0.003f, 0.078f, 20.0f);
        appendBox(verts, indices,  0.037f, 0.012f, -0.014f, 0.0015f, 0.003f, 0.078f, 20.0f);

        endSubMesh(indices);

        // ------------------------------------------------------------------
        // 3. MEASUREMENT TRIGGER & REAR CONTROL BUTTONS
        // ------------------------------------------------------------------
        beginSubMesh(indices, IRMaterialType::MatteTrigger);

        // Ergonomic curved trigger underneath front barrel (Z = -0.020, Y = -0.012)
        appendTiltedBoxX(verts, indices, 0.0f, -0.011f, -0.020f, 0.0085f, 0.016f, 0.007f, -0.25f, 22.0f);

        // 3 tactile control buttons below the LCD display (MODE, LASER, HOLD/SET)
        const float btnXs[3] = {-0.018f, 0.000f, 0.018f};
        for (int b = 0; b < 3; ++b) {
            appendTiltedBoxX(verts, indices, btnXs[b], 0.006f, 0.077f, 0.0055f, 0.0045f, 0.003f, lcdTilt, 24.0f);
        }

        endSubMesh(indices);

        // ------------------------------------------------------------------
        // 4. BRUSHED METAL LENS BEZEL RING & SIDE CASING SCREWS
        // ------------------------------------------------------------------
        beginSubMesh(indices, IRMaterialType::BrushedMetal);
        // Metallic optical bezel ring around front IR aperture
        appendCylinderZ(verts, indices, 0.0f, 0.034f, -0.119f, -0.122f, 0.0185f, 0.0185f, 20);
        // 4 recessed side machine screws
        appendBox(verts, indices, -0.0375f, 0.056f, -0.068f, 0.0012f, 0.0025f, 0.0025f, 30.0f);
        appendBox(verts, indices,  0.0375f, 0.056f, -0.068f, 0.0012f, 0.0025f, 0.0025f, 30.0f);
        appendBox(verts, indices, -0.0375f, 0.056f,  0.042f, 0.0012f, 0.0025f, 0.0025f, 30.0f);
        appendBox(verts, indices,  0.0375f, 0.056f,  0.042f, 0.0012f, 0.0025f, 0.0025f, 30.0f);
        endSubMesh(indices);

        // ------------------------------------------------------------------
        // 5. CIRCULAR INFRARED FRESNEL SENSOR LENS (~0.035m diameter)
        // ------------------------------------------------------------------
        beginSubMesh(indices, IRMaterialType::InfraredLens);
        appendCylinderZ(verts, indices, 0.0f, 0.034f, -0.118f, -0.121f, 0.0165f, 0.0165f, 20);
        endSubMesh(indices);

        // ------------------------------------------------------------------
        // 6. SMALL AIMING LASER APERTURE ABOVE INFRARED LENS
        // ------------------------------------------------------------------
        beginSubMesh(indices, IRMaterialType::LaserAperture);
        appendCylinderZ(verts, indices, 0.0f, 0.058f, -0.111f, -0.114f, 0.0032f, 0.0032f, 12);
        endSubMesh(indices);

        // ------------------------------------------------------------------
        // 7. LARGE RECTANGULAR BACKLIT LCD SCREEN FACING PLAYER (+Z)
        // ------------------------------------------------------------------
        beginSubMesh(indices, IRMaterialType::LcdScreen);
        {
            float c = std::cos(lcdTilt);
            float s = std::sin(lcdTilt);
            auto xform = [&](float lx, float ly, float lz) -> Vec3 {
                return Vec3(
                    lx,
                    lcdCenterY + ly * c - lz * s,
                    lcdCenterZ + ly * s + lz * c
                );
            };
            Vec3 n = Vec3(0.0f, -s, c).normalized();
            float hw = 0.0305f;
            float hh = 0.0265f;
            float zOff = 0.0035f;
            appendQuad(
                verts, indices,
                xform(-hw, -hh, zOff),
                xform( hw, -hh, zOff),
                xform( hw,  hh, zOff),
                xform(-hw,  hh, zOff),
                n,
                0.0f, 1.0f, 1.0f, 0.0f
            );
        }
        endSubMesh(indices);

        vao = gles::createVertexArray();
        vbo = gles::createBuffer(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(verts.size() * sizeof(IRVertex)),
            verts.data(),
            GL_STATIC_DRAW
        );
        ibo = gles::createBuffer(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned short)),
            indices.data(),
            GL_STATIC_DRAW
        );

        if (!vao || !vbo || !ibo) return false;

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(IRVertex), reinterpret_cast<const void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(IRVertex), reinterpret_cast<const void*>(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(IRVertex), reinterpret_cast<const void*>(6 * sizeof(float)));
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

        return true;
    }

    void render(
        const IRThermometerMaterialLibrary& materials,
        const Mat4& mvp,
        const Mat4& model,
        const Vec3& cameraPos,
        const Vec3& lightDir,
        const Vec3& lightColor,
        const Vec3& ambientColor,
        bool laserActive
    ) const {
        if (!vao || !vbo || !ibo) return;

        materials.beginPass(mvp, model, cameraPos, lightDir, lightColor, ambientColor);
        glBindVertexArray(vao);

        for (size_t i = 0; i < subMeshes.size(); ++i) {
            const IRSubMesh& sm = subMeshes[i];
            if (sm.material == IRMaterialType::LcdScreen) {
                // Soft grey-green industrial LCD backlight
                materials.bindMaterial(sm.material, Vec3(0.18f, 0.30f, 0.22f), 0.32f);
            } else if (sm.material == IRMaterialType::LaserAperture) {
                materials.bindMaterial(
                    sm.material,
                    Vec3(1.0f, 0.12f, 0.08f),
                    laserActive ? 1.45f : 0.15f
                );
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

        glBindVertexArray(0);
    }

    void shutdown() {
        subMeshes.clear();
        gles::deleteVertexArray(vao);
        gles::deleteBuffer(vbo);
        gles::deleteBuffer(ibo);
    }
};

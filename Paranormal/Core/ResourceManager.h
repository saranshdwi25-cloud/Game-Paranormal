#pragma once
#include <GLES3/gl3.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>
#include <cstring>
#include "../graphics/openGLES.h"
#include "../graphics/math3d.h"

struct ResourceStats {
    uint32_t textureCreationCount = 0;
    uint32_t textureUploadCount = 0;
    uint32_t mipmapGenCount = 0;
    uint32_t meshCreationCount = 0;
    uint32_t modelPrototypeCount = 0;
    uint32_t gpuBufferCreationCount = 0;
    uint64_t totalBufferUploadBytes = 0;
    uint64_t frameBufferUploadBytes = 0;
    uint32_t cacheHits = 0;
    uint32_t cacheMisses = 0;
    uint32_t duplicateResourceAttempts = 0;
    uint32_t instancedDrawCalls = 0;
    uint32_t instancedObjectCount = 0;
};

struct CachedTexture {
    std::string key;
    GLuint id = 0;
    int width = 0;
    int height = 0;
    bool hasMipmaps = false;
    float anisotropy = 1.0f;
};

struct CachedShaderProgram {
    std::string key;
    GLuint program = 0;
};

struct CachedMeshPrototype {
    std::string key;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ibo = 0;
    GLuint instanceVbo = 0;
    uint32_t indexCount = 0;
    uint32_t instanceCount = 0;
    int materialType = 0;
    bool castsShadow = true;
    Vec3 localBoundsCenter = Vec3(0.0f, 0.0f, 0.0f);
    float localBoundsRadius = 1.0f;
    Vec3 worldBoundsCenter = Vec3(0.0f, 0.0f, 0.0f);
    float worldBoundsRadius = 100.0f;
};

class ResourceManager {
private:
    std::unordered_map<std::string, CachedTexture> textures;
    std::unordered_map<std::string, CachedShaderProgram> shaders;
    std::unordered_map<std::string, CachedMeshPrototype> prototypes;
    ResourceStats stats;

public:
    ResourceStats& getStats() { return stats; }
    const ResourceStats& getStats() const { return stats; }

    void beginFrame() {
        stats.frameBufferUploadBytes = 0;
        stats.instancedDrawCalls = 0;
        stats.instancedObjectCount = 0;
    }

    void recordBufferUpload(size_t bytes) {
        stats.totalBufferUploadBytes += static_cast<uint64_t>(bytes);
        stats.frameBufferUploadBytes += static_cast<uint64_t>(bytes);
    }

    void recordBufferCreated(size_t initialBytes = 0) {
        ++stats.gpuBufferCreationCount;
        if (initialBytes > 0) {
            recordBufferUpload(initialBytes);
        }
    }

    CachedTexture* getTexture(const std::string& key) {
        auto it = textures.find(key);
        if (it != textures.end() && it->second.id != 0) {
            ++stats.cacheHits;
            return &it->second;
        }
        ++stats.cacheMisses;
        return nullptr;
    }

    CachedTexture* uploadTextureRGBA8(
        const std::string& key,
        int width,
        int height,
        const uint8_t* rgbaPixels,
        float aniso = 1.0f,
        bool generateMips = true
    ) {
        auto it = textures.find(key);
        if (it != textures.end() && it->second.id != 0) {
            ++stats.cacheHits;
            ++stats.duplicateResourceAttempts;
            return &it->second;
        }

        GLuint tex = 0;
        glGenTextures(1, &tex);
        if (!tex) return nullptr;

        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, generateMips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        if (aniso > 1.0f) {
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, aniso);
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
        ++stats.textureCreationCount;
        ++stats.textureUploadCount;

        if (generateMips) {
            glGenerateMipmap(GL_TEXTURE_2D);
            ++stats.mipmapGenCount;
        }
        glBindTexture(GL_TEXTURE_2D, 0);

        CachedTexture entry;
        entry.key = key;
        entry.id = tex;
        entry.width = width;
        entry.height = height;
        entry.hasMipmaps = generateMips;
        entry.anisotropy = aniso;

        auto inserted = textures.emplace(key, entry);
        return &inserted.first->second;
    }

    void updateAllTextureAnisotropy(float aniso) {
        for (auto& kv : textures) {
            CachedTexture& tex = kv.second;
            if (tex.id != 0 && std::fabs(tex.anisotropy - aniso) > 0.01f) {
                tex.anisotropy = aniso;
                glBindTexture(GL_TEXTURE_2D, tex.id);
                glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, aniso);
            }
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    GLuint getOrCreateShaderProgram(
        const std::string& key,
        const char* vsSource,
        const char* fsSource,
        const char* debugLabel
    ) {
        auto it = shaders.find(key);
        if (it != shaders.end() && it->second.program != 0) {
            ++stats.cacheHits;
            return it->second.program;
        }
        ++stats.cacheMisses;
        GLuint prog = gles::createProgram(vsSource, fsSource, nullptr, 0, debugLabel);
        if (!prog) return 0;

        CachedShaderProgram entry;
        entry.key = key;
        entry.program = prog;
        shaders.emplace(key, entry);
        return prog;
    }

    CachedMeshPrototype* getPrototype(const std::string& key) {
        auto it = prototypes.find(key);
        if (it != prototypes.end() && it->second.vao != 0) {
            ++stats.cacheHits;
            return &it->second;
        }
        ++stats.cacheMisses;
        return nullptr;
    }

    CachedMeshPrototype* registerPrototype(const CachedMeshPrototype& proto) {
        auto it = prototypes.find(proto.key);
        if (it != prototypes.end() && it->second.vao != 0) {
            ++stats.cacheHits;
            ++stats.duplicateResourceAttempts;
            return &it->second;
        }
        ++stats.meshCreationCount;
        ++stats.modelPrototypeCount;
        auto inserted = prototypes.emplace(proto.key, proto);
        return &inserted.first->second;
    }

    const std::unordered_map<std::string, CachedMeshPrototype>& getAllPrototypes() const {
        return prototypes;
    }

    void destroyPrototypesOnly() {
        for (auto& kv : prototypes) {
            CachedMeshPrototype& p = kv.second;
            gles::deleteVertexArray(p.vao);
            gles::deleteBuffer(p.vbo);
            gles::deleteBuffer(p.ibo);
            gles::deleteBuffer(p.instanceVbo);
        }
        prototypes.clear();
    }

    void shutdown() {
        destroyPrototypesOnly();

        for (auto& kv : textures) {
            gles::deleteTexture(kv.second.id);
        }
        textures.clear();

        for (auto& kv : shaders) {
            gles::deleteProgram(kv.second.program);
        }
        shaders.clear();
    }
};

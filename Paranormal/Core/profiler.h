#pragma once
#include <SDL2/SDL.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <string>

struct FrameCounters {
    uint32_t drawCalls = 0;
    uint32_t triangles = 0;
    uint32_t visibleBatches = 0;
    uint32_t culledBatches = 0;
    uint32_t shadowDraws = 0;
    uint32_t shadowCulled = 0;
    uint32_t shaderSwitches = 0;
    uint32_t textureSwitches = 0;
    uint32_t fboSwitches = 0;
    uint32_t activeLights = 0;
    uint32_t collisionQueries = 0;
    uint32_t heapAllocations = 0;
};

struct FrameTimingsMs {
    float totalFrameMs = 16.67f;
    float cpuFrameMs = 8.0f;
    float gpuFrameMs = -1.0f;
    float gameLogicMs = 0.0f;
    float physicsMs = 0.0f;
    float collisionMs = 0.0f;
    float shadowPassMs = 0.0f;
    float worldPassMs = 0.0f;
    float lightingSetupMs = 0.0f;
    float postProcessMs = 0.0f;
    float uiPassMs = 0.0f;
};

class EngineProfiler {
public:
    static constexpr int HISTORY_LEN = 120;

private:
    double invFreqMs = 0.001;
    uint64_t frameStartTick = 0;

    float frameHistoryMs[HISTORY_LEN];
    int historyCount = 0;
    int historyCursor = 0;

    float rollingAvgFps = 60.0f;
    float rolling1PercentLowFps = 60.0f;
    float rollingAvgFrameMs = 16.67f;
    float frameJitterMs = 0.0f;

    size_t staticGeometryBytes = 0;
    size_t textureMemoryBytes = 0;

    FrameCounters currentCounters;
    FrameCounters lastCounters;
    FrameTimingsMs currentTimings;
    FrameTimingsMs lastTimings;

public:
    EngineProfiler() {
        uint64_t freq = SDL_GetPerformanceFrequency();
        invFreqMs = (freq > 0) ? (1000.0 / static_cast<double>(freq)) : 0.001;
        for (int i = 0; i < HISTORY_LEN; ++i) {
            frameHistoryMs[i] = 16.67f;
        }
    }

    uint64_t nowTicks() const {
        return SDL_GetPerformanceCounter();
    }

    float ticksToMs(uint64_t startTick, uint64_t endTick) const {
        if (endTick <= startTick) return 0.0f;
        return static_cast<float>(static_cast<double>(endTick - startTick) * invFreqMs);
    }

    void setMemoryFootprint(size_t geomBytes, size_t texBytes) {
        staticGeometryBytes = geomBytes;
        textureMemoryBytes = texBytes;
    }

    void beginFrame() {
        frameStartTick = nowTicks();
        currentCounters = FrameCounters{};
        currentTimings = FrameTimingsMs{};
    }

    FrameCounters& counters() { return currentCounters; }
    FrameTimingsMs& timings() { return currentTimings; }

    void endFrame(float latestGpuMs) {
        uint64_t endTick = nowTicks();
        currentTimings.totalFrameMs = ticksToMs(frameStartTick, endTick);
        currentTimings.cpuFrameMs =
            currentTimings.gameLogicMs +
            currentTimings.physicsMs +
            currentTimings.collisionMs +
            currentTimings.shadowPassMs +
            currentTimings.worldPassMs +
            currentTimings.postProcessMs +
            currentTimings.uiPassMs;
        currentTimings.gpuFrameMs = latestGpuMs;

        lastCounters = currentCounters;
        lastTimings = currentTimings;

        float sampleMs = (currentTimings.totalFrameMs > 0.05f) ? currentTimings.totalFrameMs : 0.05f;
        frameHistoryMs[historyCursor] = sampleMs;
        historyCursor = (historyCursor + 1) % HISTORY_LEN;
        if (historyCount < HISTORY_LEN) {
            ++historyCount;
        }

        if (historyCount > 0) {
            float sorted[HISTORY_LEN];
            float sum = 0.0f;
            for (int i = 0; i < historyCount; ++i) {
                sorted[i] = frameHistoryMs[i];
                sum += sorted[i];
            }
            std::sort(sorted, sorted + historyCount);

            float avgMs = sum / static_cast<float>(historyCount);
            rollingAvgFrameMs = avgMs;
            rollingAvgFps = (avgMs > 0.001f) ? (1000.0f / avgMs) : 0.0f;

            // 99th percentile frame time -> 1% low FPS
            int p99Idx = std::min(historyCount - 1, std::max(0, static_cast<int>(historyCount * 0.99f)));
            float p99Ms = sorted[p99Idx];
            rolling1PercentLowFps = (p99Ms > 0.001f) ? (1000.0f / p99Ms) : 0.0f;

            int p50Idx = historyCount / 2;
            frameJitterMs = std::max(0.0f, p99Ms - sorted[p50Idx]);
        }
    }

    const FrameCounters& getLastCounters() const { return lastCounters; }
    const FrameTimingsMs& getLastTimings() const { return lastTimings; }
    float getRollingAvgFps() const { return rollingAvgFps; }
    float getRolling1PercentLowFps() const { return rolling1PercentLowFps; }
    float getRollingAvgFrameMs() const { return rollingAvgFrameMs; }
    float getFrameJitterMs() const { return frameJitterMs; }
    size_t getStaticGeometryBytes() const { return staticGeometryBytes; }
    size_t getTextureMemoryBytes() const { return textureMemoryBytes; }

    bool exportReport(const char* filepath, const char* presetName, int internalW, int internalH) const {
        FILE* fp = std::fopen(filepath, "wb");
        if (!fp) return false;
        std::fprintf(
            fp,
            "PARANORMAL ENGINE PROFILE REPORT\n"
            "Preset: %s | Internal Res: %dx%d\n"
            "Rolling Avg FPS: %.2f | 1%% Low FPS: %.2f | Avg Frame: %.2f ms | Jitter: %.2f ms\n"
            "CPU Breakdown (ms): Logic=%.3f | Physics=%.3f | Collision=%.3f | Shadow=%.3f | World=%.3f | Post=%.3f | UI=%.3f\n"
            "GPU Frame Time (ms): %.3f\n"
            "Draw Calls: %u | Triangles: %u | Visible Batches: %u | Culled Batches: %u\n"
            "Shadow Draws: %u | Shadow Culled: %u | Active Lights: %u | Collision Queries: %u\n"
            "State Switches: Shader=%u | Texture=%u | FBO=%u\n"
            "Static VRAM Footprint: Geometry=%.2f KB | Textures=%.2f KB\n",
            presetName ? presetName : "MEDIUM",
            internalW, internalH,
            static_cast<double>(rollingAvgFps),
            static_cast<double>(rolling1PercentLowFps),
            static_cast<double>(rollingAvgFrameMs),
            static_cast<double>(frameJitterMs),
            static_cast<double>(lastTimings.gameLogicMs),
            static_cast<double>(lastTimings.physicsMs),
            static_cast<double>(lastTimings.collisionMs),
            static_cast<double>(lastTimings.shadowPassMs),
            static_cast<double>(lastTimings.worldPassMs),
            static_cast<double>(lastTimings.postProcessMs),
            static_cast<double>(lastTimings.uiPassMs),
            static_cast<double>(lastTimings.gpuFrameMs),
            lastCounters.drawCalls,
            lastCounters.triangles,
            lastCounters.visibleBatches,
            lastCounters.culledBatches,
            lastCounters.shadowDraws,
            lastCounters.shadowCulled,
            lastCounters.activeLights,
            lastCounters.collisionQueries,
            lastCounters.shaderSwitches,
            lastCounters.textureSwitches,
            lastCounters.fboSwitches,
            static_cast<double>(staticGeometryBytes) / 1024.0,
            static_cast<double>(textureMemoryBytes) / 1024.0
        );
        std::fclose(fp);
        return true;
    }
};

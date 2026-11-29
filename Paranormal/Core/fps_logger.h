#pragma once
#include <SDL2/SDL.h>
#include <cstdint>
#include <cstdio>
#include <string>

class FPSLogger {
private:
    uint64_t totalFrames = 0;
    uint64_t startCounter = 0;
    double counterFrequency = 1.0;
    bool running = false;
    std::string resolvedOutputPath;

    static std::string extractDirectory(const char* filePath) {
        if (!filePath) return std::string();
        std::string s(filePath);
        size_t pos = s.find_last_of("/\\");
        if (pos == std::string::npos) return std::string();
        return s.substr(0, pos + 1);
    }

    static bool isPathWritable(const std::string& path) {
        FILE* fp = std::fopen(path.c_str(), "ab");
        if (fp != nullptr) {
            std::fclose(fp);
            return true;
        }
        return false;
    }

    static std::string resolveLogFilePath() {
        // 1. Runtime working directory (alongside main.cpp in standard desktop/Cxxdroid launches)
        if (isPathWritable("fps_log.txt")) {
            return std::string("fps_log.txt");
        }

        // 2. Directory containing main.cpp / Core/ (for Cxxdroid when CWD is app cache)
        std::string coreDir = extractDirectory(__FILE__);
        if (!coreDir.empty()) {
            // Core/ is one level inside project root (Paranormal/Core/fps_logger.h -> Paranormal/)
            std::string trimmed = coreDir;
            if (trimmed.back() == '/' || trimmed.back() == '\\') trimmed.pop_back();
            size_t parentSlash = trimmed.find_last_of("/\\");
            if (parentSlash != std::string::npos) {
                std::string rootDir = trimmed.substr(0, parentSlash + 1) + "fps_log.txt";
                if (isPathWritable(rootDir)) {
                    return rootDir;
                }
            }
        }

        // 3. Fallback to Android / SDL2 writable internal storage
        char* prefPath = SDL_GetPrefPath("ParanormalStudio", "Paranormal");
        if (prefPath != nullptr) {
            std::string fullPath(prefPath);
            SDL_free(prefPath);
            if (!fullPath.empty() && fullPath.back() != '/' && fullPath.back() != '\\') {
                fullPath.push_back('/');
            }
            fullPath += "fps_log.txt";
            return fullPath;
        }

        return std::string("fps_log.txt");
    }

    void flushCurrentAverageToFile() const {
        if (totalFrames == 0 || resolvedOutputPath.empty()) return;

        uint64_t nowCounter = SDL_GetPerformanceCounter();
        double elapsedSeconds = (nowCounter >= startCounter)
            ? (static_cast<double>(nowCounter - startCounter) / counterFrequency)
            : 0.0;

        double avgFps = (elapsedSeconds > 0.0001)
            ? (static_cast<double>(totalFrames) / elapsedSeconds)
            : 0.0;

        FILE* fp = std::fopen(resolvedOutputPath.c_str(), "wb");
        if (fp == nullptr) return;

        // Exact required single-line format with no extra lines, timestamps, or debug text
        std::fprintf(fp, "avg frame rate: %.2f\n", avgFps);
        std::fflush(fp);
        std::fclose(fp);
    }

public:
    void beginSession() {
        totalFrames = 0;
        uint64_t freq = SDL_GetPerformanceFrequency();
        counterFrequency = (freq > 0) ? static_cast<double>(freq) : 1000000.0;
        startCounter = SDL_GetPerformanceCounter();
        resolvedOutputPath = resolveLogFilePath();
        running = true;
    }

    void recordFrame() {
        if (!running) return;
        ++totalFrames;
        // Periodic overwrite checkpoint so Android Back-button / process termination never leaves a 0-byte file
        if ((totalFrames % 60ULL) == 0ULL) {
            flushCurrentAverageToFile();
        }
    }

    void endSessionAndWrite() {
        if (!running) return;
        flushCurrentAverageToFile();
        running = false;
    }

    const std::string& getOutputPath() const { return resolvedOutputPath; }
};

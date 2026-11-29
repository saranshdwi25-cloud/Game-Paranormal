#pragma once
#include <SDL2/SDL.h>
#include <GLES3/gl3.h>
#include <GLES3/gl3ext.h>
#include <cstdio>
#include <cstring>

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

// Optional GL_EXT_disjoint_timer_query constants for non-intrusive GPU timing diagnostics
#ifndef GL_TIME_ELAPSED_EXT
#define GL_TIME_ELAPSED_EXT 0x88BF
#endif
#ifndef GL_GPU_DISJOINT_EXT
#define GL_GPU_DISJOINT_EXT 0x8FBB
#endif
#ifndef GL_QUERY_RESULT_EXT
#define GL_QUERY_RESULT_EXT 0x8866
#endif
#ifndef GL_QUERY_RESULT_AVAILABLE_EXT
#define GL_QUERY_RESULT_AVAILABLE_EXT 0x8867
#endif

namespace gles {

typedef void (GL_APIENTRYP PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC)(
    GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level, GLsizei samples);
typedef void (GL_APIENTRYP PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC)(
    GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height);

inline PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC pglFramebufferTexture2DMultisampleEXT = nullptr;
inline PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC pglRenderbufferStorageMultisampleEXT = nullptr;

struct AttribBinding {
    GLuint index;
    const char* name;
};

struct Capabilities {
    GLint majorVersion = 0;
    GLint minorVersion = 0;
    GLint maxTextureSize = 0;
    GLint maxCubeMapTextureSize = 0;
    GLint maxColorAttachments = 0;
    GLint maxDrawBuffers = 0;
    GLint maxVertexAttribs = 0;
    GLint maxUniformBlockSize = 0;
    GLint maxSamples = 0;
    float maxAnisotropy = 1.0f;
    bool es3Supported = false;
    bool colorBufferFloatSupported = false;
    bool colorBufferHalfFloatSupported = false;
    bool multisampledRenderToTextureSupported = false;
    bool textureFilterAnisotropic = false;
    bool disjointTimerQuerySupported = false;
};

class GpuTimer {
private:
    typedef void (GL_APIENTRY* PFNGLBEGINQUERYEXTPROC)(GLenum, GLuint);
    typedef void (GL_APIENTRY* PFNGLENDQUERYEXTPROC)(GLenum);
    typedef void (GL_APIENTRY* PFNGLGETQUERYOBJECTUI64VEXTPROC)(GLuint, GLenum, GLuint64*);

    PFNGLBEGINQUERYEXTPROC pglBeginQueryEXT = nullptr;
    PFNGLENDQUERYEXTPROC pglEndQueryEXT = nullptr;
    PFNGLGETQUERYOBJECTUI64VEXTPROC pglGetQueryObjectui64vEXT = nullptr;

    GLuint queries[2] = {0, 0};
    int writeIdx = 0;
    bool queryIssued[2] = {false, false};
    bool supported = false;
    float lastGpuMs = -1.0f;

public:
    void initialize(bool extSupported) {
        shutdown();
        if (!extSupported) return;

        pglBeginQueryEXT = reinterpret_cast<PFNGLBEGINQUERYEXTPROC>(SDL_GL_GetProcAddress("glBeginQueryEXT"));
        pglEndQueryEXT = reinterpret_cast<PFNGLENDQUERYEXTPROC>(SDL_GL_GetProcAddress("glEndQueryEXT"));
        pglGetQueryObjectui64vEXT = reinterpret_cast<PFNGLGETQUERYOBJECTUI64VEXTPROC>(SDL_GL_GetProcAddress("glGetQueryObjectui64vEXT"));

        if (!pglBeginQueryEXT || !pglEndQueryEXT || !pglGetQueryObjectui64vEXT) {
            pglBeginQueryEXT = nullptr;
            pglEndQueryEXT = nullptr;
            pglGetQueryObjectui64vEXT = nullptr;
            return;
        }

        glGenQueries(2, queries);
        if (queries[0] != 0 && queries[1] != 0) {
            supported = true;
        }
    }

    bool isSupported() const { return supported; }
    float getLastGpuMs() const { return lastGpuMs; }

    void beginFrame() {
        if (!supported) return;

        int readIdx = 1 - writeIdx;
        if (queryIssued[readIdx]) {
            GLuint available = 0;
            glGetQueryObjectuiv(queries[readIdx], GL_QUERY_RESULT_AVAILABLE_EXT, &available);
            if (available) {
                GLint disjoint = 0;
                glGetIntegerv(GL_GPU_DISJOINT_EXT, &disjoint);
                if (!disjoint) {
                    GLuint64 elapsedNs = 0;
                    pglGetQueryObjectui64vEXT(queries[readIdx], GL_QUERY_RESULT_EXT, &elapsedNs);
                    lastGpuMs = static_cast<float>(static_cast<double>(elapsedNs) * 1e-6);
                }
                queryIssued[readIdx] = false;
            }
        }

        if (!queryIssued[writeIdx]) {
            pglBeginQueryEXT(GL_TIME_ELAPSED_EXT, queries[writeIdx]);
        }
    }

    void endFrame() {
        if (!supported) return;
        if (!queryIssued[writeIdx]) {
            pglEndQueryEXT(GL_TIME_ELAPSED_EXT);
            queryIssued[writeIdx] = true;
            writeIdx = 1 - writeIdx;
        }
    }

    void shutdown() {
        if (queries[0] != 0 || queries[1] != 0) {
            glDeleteQueries(2, queries);
            queries[0] = queries[1] = 0;
        }
        queryIssued[0] = queryIssued[1] = false;
        supported = false;
        lastGpuMs = -1.0f;
    }
};

inline bool queryAndValidateCapabilities(Capabilities& outCaps) {
    outCaps = Capabilities{};

    const char* versionStr = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const char* glslStr    = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));
    const char* renderer   = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const char* vendor     = reinterpret_cast<const char*>(glGetString(GL_VENDOR));

    glGetIntegerv(GL_MAJOR_VERSION, &outCaps.majorVersion);
    glGetIntegerv(GL_MINOR_VERSION, &outCaps.minorVersion);

    if (outCaps.majorVersion == 0 && versionStr) {
        int maj = 0, min = 0;
        if (std::sscanf(versionStr, "OpenGL ES %d.%d", &maj, &min) == 2) {
            outCaps.majorVersion = maj;
            outCaps.minorVersion = min;
        }
    }

    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &outCaps.maxTextureSize);
    glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &outCaps.maxCubeMapTextureSize);
    glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &outCaps.maxColorAttachments);
    glGetIntegerv(GL_MAX_DRAW_BUFFERS, &outCaps.maxDrawBuffers);
    glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &outCaps.maxVertexAttribs);
    glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &outCaps.maxUniformBlockSize);
    glGetIntegerv(GL_MAX_SAMPLES, &outCaps.maxSamples);

    GLint numExtensions = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);
    for (GLint i = 0; i < numExtensions; ++i) {
        const char* ext = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
        if (!ext) continue;
        if (std::strcmp(ext, "GL_EXT_color_buffer_float") == 0) {
            outCaps.colorBufferFloatSupported = true;
        }
        if (std::strcmp(ext, "GL_EXT_color_buffer_half_float") == 0) {
            outCaps.colorBufferHalfFloatSupported = true;
        }
        if (std::strcmp(ext, "GL_EXT_multisampled_render_to_texture") == 0) {
            outCaps.multisampledRenderToTextureSupported = true;
        }
        if (std::strcmp(ext, "GL_EXT_texture_filter_anisotropic") == 0) {
            outCaps.textureFilterAnisotropic = true;
        }
        if (std::strcmp(ext, "GL_EXT_disjoint_timer_query") == 0) {
            outCaps.disjointTimerQuerySupported = true;
        }
    }

    if (outCaps.multisampledRenderToTextureSupported) {
        pglFramebufferTexture2DMultisampleEXT =
            reinterpret_cast<PFNGLFRAMEBUFFERTEXTURE2DMULTISAMPLEEXTPROC>(
                SDL_GL_GetProcAddress("glFramebufferTexture2DMultisampleEXT"));
        pglRenderbufferStorageMultisampleEXT =
            reinterpret_cast<PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC>(
                SDL_GL_GetProcAddress("glRenderbufferStorageMultisampleEXT"));
        outCaps.multisampledRenderToTextureSupported =
            pglFramebufferTexture2DMultisampleEXT != nullptr &&
            pglRenderbufferStorageMultisampleEXT != nullptr;
    }

    if (outCaps.textureFilterAnisotropic) {
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &outCaps.maxAnisotropy);
        if (outCaps.maxAnisotropy < 1.0f) outCaps.maxAnisotropy = 1.0f;
    }

    outCaps.es3Supported = (outCaps.majorVersion >= 3);

    SDL_Log("GLES3 Capabilities: Version=%s (%d.%d) | GLSL=%s | Renderer=%s | Vendor=%s",
            versionStr ? versionStr : "Unknown",
            outCaps.majorVersion,
            outCaps.minorVersion,
            glslStr ? glslStr : "Unknown",
            renderer ? renderer : "Unknown",
            vendor ? vendor : "Unknown");
    SDL_Log("GLES3 Limits: MaxTex=%d | MaxSamples=%d | MaxAniso=%.1f | HalfFloatFBO=%d | MSRTT=%d | GpuTimer=%d",
            outCaps.maxTextureSize,
            outCaps.maxSamples,
            static_cast<double>(outCaps.maxAnisotropy),
            outCaps.colorBufferHalfFloatSupported ? 1 : 0,
            outCaps.multisampledRenderToTextureSupported ? 1 : 0,
            outCaps.disjointTimerQuerySupported ? 1 : 0);

    if (!outCaps.es3Supported) {
        SDL_Log("CRITICAL ERROR: OpenGL ES 3.0 is required, but device reported ES %d.%d.",
                outCaps.majorVersion, outCaps.minorVersion);
        return false;
    }

    if (outCaps.maxTextureSize < 1024 || outCaps.maxColorAttachments < 1) {
        SDL_Log("CRITICAL ERROR: Device GPU limits below minimum ES 3.0 baseline.");
        return false;
    }

    return true;
}

inline GLuint compileShader(GLenum type, const char* source, const char* label = "Shader") {
    if (!source) return 0;

    GLuint shader = glCreateShader(type);
    if (!shader) {
        SDL_Log("GLES3: glCreateShader failed for %s", label);
        return 0;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[1024] = {0};
        glGetShaderInfoLog(shader, sizeof(log) - 1, nullptr, log);
        const char* typeName = (type == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT";
        SDL_Log("GLES3 [%s - %s] compile error:\n%s", label, typeName, log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

inline GLuint createProgram(
    const char* vsSource,
    const char* fsSource,
    const AttribBinding* attribs = nullptr,
    int attribCount = 0,
    const char* label = "Program"
) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vsSource, label);
    if (!vs) return 0;

    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSource, label);
    if (!fs) {
        glDeleteShader(vs);
        return 0;
    }

    GLuint program = glCreateProgram();
    if (!program) {
        SDL_Log("GLES3: glCreateProgram failed for %s", label);
        glDeleteShader(vs);
        glDeleteShader(fs);
        return 0;
    }

    glAttachShader(program, vs);
    glAttachShader(program, fs);

    if (attribs && attribCount > 0) {
        for (int i = 0; i < attribCount; ++i) {
            glBindAttribLocation(program, attribs[i].index, attribs[i].name);
        }
    }

    glLinkProgram(program);

    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);

    glDetachShader(program, vs);
    glDetachShader(program, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);

    if (!linked) {
        char log[1024] = {0};
        glGetProgramInfoLog(program, sizeof(log) - 1, nullptr, log);
        SDL_Log("GLES3 [%s] link error:\n%s", label, log);
        glDeleteProgram(program);
        return 0;
    }

    return program;
}

inline GLuint createVertexArray() {
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    return vao;
}

inline void deleteVertexArray(GLuint& vao) {
    if (vao != 0) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
}

inline GLuint createBuffer(GLenum target, GLsizeiptr size, const void* data, GLenum usage) {
    GLuint buffer = 0;
    glGenBuffers(1, &buffer);
    if (!buffer) return 0;
    glBindBuffer(target, buffer);
    glBufferData(target, size, data, usage);
    glBindBuffer(target, 0);
    return buffer;
}

inline void deleteBuffer(GLuint& buffer) {
    if (buffer != 0) {
        glDeleteBuffers(1, &buffer);
        buffer = 0;
    }
}

inline void deleteTexture(GLuint& tex) {
    if (tex != 0) {
        glDeleteTextures(1, &tex);
        tex = 0;
    }
}

inline void deleteFramebuffer(GLuint& fbo) {
    if (fbo != 0) {
        glDeleteFramebuffers(1, &fbo);
        fbo = 0;
    }
}

inline void deleteRenderbuffer(GLuint& rbo) {
    if (rbo != 0) {
        glDeleteRenderbuffers(1, &rbo);
        rbo = 0;
    }
}

inline void deleteProgram(GLuint& program) {
    if (program != 0) {
        glDeleteProgram(program);
        program = 0;
    }
}

inline bool validateFramebuffer(GLenum target = GL_FRAMEBUFFER, const char* label = "FBO") {
    GLenum status = glCheckFramebufferStatus(target);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        SDL_Log("GLES3 [%s] incomplete framebuffer status: 0x%04X", label, static_cast<unsigned int>(status));
        return false;
    }
    return true;
}

inline void checkError(const char* stage) {
    GLenum err = glGetError();
    while (err != GL_NO_ERROR) {
        SDL_Log("GLES3 error 0x%04X at %s", static_cast<unsigned int>(err), stage);
        err = glGetError();
    }
}

} // namespace gles

#pragma once
#include <SDL2/SDL.h>
#include <GLES3/gl3.h>
#include <vector>
#include <cstring>
#include <cctype>
#include <cstdint>
#include "openGLES.h"

enum class TextAlign {
    Left,
    Center,
    Right
};

class TextRenderer {
private:
    struct TextVertex {
        float x, y;
        float r, g, b, a;
    };

    GLuint program = 0;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizeiptr vboCapacityBytes = 0;
    GLint uViewportSizeLoc = -1;

    float viewportW = 1600.0f;
    float viewportH = 720.0f;
    bool activeBatch = false;
    bool initialized = false;

    std::vector<TextVertex> vertices;
    uint64_t currentFrameHash = 14695981039346656037ULL;
    uint64_t uploadedGpuHash = 0;
    GLsizei uploadedVertexCount = 0;
    size_t lastFrameUploadBytes = 0;

    static uint64_t fnv1aHashBytes(uint64_t h, const void* data, size_t len) {
        const uint8_t* p = static_cast<const uint8_t*>(data);
        for (size_t i = 0; i < len; ++i) {
            h ^= static_cast<uint64_t>(p[i]);
            h *= 1099511628211ULL;
        }
        return h;
    }

    static const unsigned char* getGlyph5x7(unsigned char rawChar) {
        unsigned char c = static_cast<unsigned char>(std::toupper(rawChar));

        static const unsigned char BLANK[7] = {0,0,0,0,0,0,0};
        static const unsigned char A[7] = {14,17,17,31,17,17,17};
        static const unsigned char B[7] = {30,17,17,30,17,17,30};
        static const unsigned char C[7] = {14,17,16,16,16,17,14};
        static const unsigned char D[7] = {30,17,17,17,17,17,30};
        static const unsigned char E[7] = {31,16,16,30,16,16,31};
        static const unsigned char F[7] = {31,16,16,30,16,16,16};
        static const unsigned char G[7] = {14,17,16,23,17,17,15};
        static const unsigned char H[7] = {17,17,17,31,17,17,17};
        static const unsigned char I[7] = {31,4,4,4,4,4,31};
        static const unsigned char J[7] = {7,2,2,2,18,18,12};
        static const unsigned char K[7] = {17,18,20,24,20,18,17};
        static const unsigned char L[7] = {16,16,16,16,16,16,31};
        static const unsigned char M[7] = {17,27,21,21,17,17,17};
        static const unsigned char N[7] = {17,25,21,19,17,17,17};
        static const unsigned char O[7] = {14,17,17,17,17,17,14};
        static const unsigned char P[7] = {30,17,17,30,16,16,16};
        static const unsigned char Q[7] = {14,17,17,17,21,18,13};
        static const unsigned char R[7] = {30,17,17,30,20,18,17};
        static const unsigned char S[7] = {15,16,16,14,1,1,30};
        static const unsigned char T[7] = {31,4,4,4,4,4,4};
        static const unsigned char U[7] = {17,17,17,17,17,17,14};
        static const unsigned char V[7] = {17,17,17,17,17,10,4};
        static const unsigned char W[7] = {17,17,17,21,21,27,17};
        static const unsigned char X[7] = {17,17,10,4,10,17,17};
        static const unsigned char Y[7] = {17,17,10,4,4,4,4};
        static const unsigned char Z[7] = {31,1,2,4,8,16,31};

        static const unsigned char N0[7] = {14,17,19,21,25,17,14};
        static const unsigned char N1[7] = {4,12,4,4,4,4,14};
        static const unsigned char N2[7] = {14,17,1,2,4,8,31};
        static const unsigned char N3[7] = {30,1,1,14,1,1,30};
        static const unsigned char N4[7] = {2,6,10,18,31,2,2};
        static const unsigned char N5[7] = {31,16,30,1,1,17,14};
        static const unsigned char N6[7] = {6,8,16,30,17,17,14};
        static const unsigned char N7[7] = {31,1,2,4,8,8,8};
        static const unsigned char N8[7] = {14,17,17,14,17,17,14};
        static const unsigned char N9[7] = {14,17,17,15,1,2,12};

        static const unsigned char DOT[7]   = {0,0,0,0,0,12,12};
        static const unsigned char COMMA[7] = {0,0,0,0,4,4,8};
        static const unsigned char COLON[7] = {0,12,12,0,12,12,0};
        static const unsigned char SEMI[7]  = {0,12,12,0,12,4,8};
        static const unsigned char DASH[7]  = {0,0,0,31,0,0,0};
        static const unsigned char PLUS[7]  = {0,4,4,31,4,4,0};
        static const unsigned char SLASH[7] = {1,2,2,4,8,8,16};
        static const unsigned char EXCL[7]  = {4,4,4,4,4,0,4};
        static const unsigned char QUES[7]  = {14,17,1,2,4,0,4};
        static const unsigned char LBRK[7]  = {14,8,8,8,8,8,14};
        static const unsigned char RBRK[7]  = {14,2,2,2,2,2,14};
        static const unsigned char LPAR[7]  = {2,4,8,8,8,4,2};
        static const unsigned char RPAR[7]  = {8,4,2,2,2,4,8};
        static const unsigned char UNDR[7]  = {0,0,0,0,0,0,31};
        static const unsigned char PCT[7]   = {25,26,2,4,8,11,19};
        static const unsigned char DEG[7]   = {12,18,18,12,0,0,0};

        switch (c) {
            case 'A': return A; case 'B': return B; case 'C': return C;
            case 'D': return D; case 'E': return E; case 'F': return F;
            case 'G': return G; case 'H': return H; case 'I': return I;
            case 'J': return J; case 'K': return K; case 'L': return L;
            case 'M': return M; case 'N': return N; case 'O': return O;
            case 'P': return P; case 'Q': return Q; case 'R': return R;
            case 'S': return S; case 'T': return T; case 'U': return U;
            case 'V': return V; case 'W': return W; case 'X': return X;
            case 'Y': return Y; case 'Z': return Z;
            case '0': return N0; case '1': return N1; case '2': return N2;
            case '3': return N3; case '4': return N4; case '5': return N5;
            case '6': return N6; case '7': return N7; case '8': return N8;
            case '9': return N9;
            case '.': return DOT; case ',': return COMMA;
            case ':': return COLON; case ';': return SEMI;
            case '-': return DASH; case '+': return PLUS; case '/': return SLASH;
            case '!': return EXCL; case '?': return QUES;
            case '[': return LBRK; case ']': return RBRK;
            case '(': return LPAR; case ')': return RPAR;
            case '_': return UNDR; case '%': return PCT;
            case 0xB0: return DEG;
            default:  return BLANK;
        }
    }

    static unsigned char nextCodePoint(const char* text, size_t& idx) {
        unsigned char c0 = static_cast<unsigned char>(text[idx]);
        if (c0 == 0xC2 && static_cast<unsigned char>(text[idx + 1]) == 0xB0) {
            idx += 2;
            return 0xB0;
        }
        ++idx;
        return c0;
    }

    static size_t countVisualGlyphs(const char* text) {
        if (!text) return 0;
        size_t count = 0;
        size_t i = 0;
        while (text[i] != '\0') {
            nextCodePoint(text, i);
            ++count;
        }
        return count;
    }

    void pushQuad(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
        vertices.push_back({x0, y0, r, g, b, a});
        vertices.push_back({x0, y1, r, g, b, a});
        vertices.push_back({x1, y1, r, g, b, a});

        vertices.push_back({x0, y0, r, g, b, a});
        vertices.push_back({x1, y1, r, g, b, a});
        vertices.push_back({x1, y0, r, g, b, a});
    }

public:
    size_t getLastFrameUploadBytes() const { return lastFrameUploadBytes; }

    bool initialize() {
        const char* vs =
            "#version 300 es\n"
            "layout(location = 0) in vec2 aPosition;\n"
            "layout(location = 1) in vec4 aColor;\n"
            "uniform vec2 uViewportSize;\n"
            "out vec4 vColor;\n"
            "void main() {\n"
            "    float ndcX = (aPosition.x / uViewportSize.x) * 2.0 - 1.0;\n"
            "    float ndcY = 1.0 - (aPosition.y / uViewportSize.y) * 2.0;\n"
            "    vColor = aColor;\n"
            "    gl_Position = vec4(ndcX, ndcY, 0.0, 1.0);\n"
            "}\n";

        const char* fs =
            "#version 300 es\n"
            "precision mediump float;\n"
            "in vec4 vColor;\n"
            "out vec4 fragColor;\n"
            "void main() {\n"
            "    fragColor = vColor;\n"
            "}\n";

        program = gles::createProgram(vs, fs, nullptr, 0, "TextRenderer_ES3");
        if (!program) return false;

        uViewportSizeLoc = glGetUniformLocation(program, "uViewportSize");

        vao = gles::createVertexArray();
        vboCapacityBytes = static_cast<GLsizeiptr>(16384 * sizeof(TextVertex));
        vbo = gles::createBuffer(GL_ARRAY_BUFFER, vboCapacityBytes, nullptr, GL_DYNAMIC_DRAW);
        if (!vao || !vbo) return false;

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex), reinterpret_cast<const void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(TextVertex), reinterpret_cast<const void*>(2 * sizeof(float)));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        vertices.reserve(8192);
        initialized = true;
        return true;
    }

    void setViewport(float width, float height) {
        viewportW = width > 1.0f ? width : 1600.0f;
        viewportH = height > 1.0f ? height : 720.0f;
    }

    float measureTextWidth(const char* text, float scale) const {
        if (!text || !text[0]) return 0.0f;
        size_t len = countVisualGlyphs(text);
        if (len == 0) return 0.0f;
        float pixelSize = 4.2f * scale;
        float glyphAdvance = 6.0f * pixelSize;
        return static_cast<float>(len) * glyphAdvance - pixelSize;
    }

    float measureTextHeight(float scale) const {
        float pixelSize = 4.2f * scale;
        return 7.0f * pixelSize;
    }

    void begin() {
        vertices.clear();
        currentFrameHash = 14695981039346656037ULL;
        lastFrameUploadBytes = 0;
        activeBatch = true;
    }

    void drawText(
        const char* text,
        float x,
        float y,
        float scale,
        float r,
        float g,
        float b,
        float a,
        TextAlign align = TextAlign::Left,
        bool centerVertically = false
    ) {
        if (!text || !text[0]) return;
        if (!activeBatch) begin();

        size_t slen = std::strlen(text);
        currentFrameHash = fnv1aHashBytes(currentFrameHash, text, slen);
        float params[7] = {x, y, scale, r, g, b, a};
        currentFrameHash = fnv1aHashBytes(currentFrameHash, params, sizeof(params));

        float pixelSize = 4.2f * scale;
        float advance = 6.0f * pixelSize;
        float totalW = measureTextWidth(text, scale);
        float totalH = measureTextHeight(scale);

        float startX = x;
        if (align == TextAlign::Center) {
            startX -= totalW * 0.5f;
        } else if (align == TextAlign::Right) {
            startX -= totalW;
        }

        float startY = centerVertically ? (y - totalH * 0.5f) : y;

        size_t strIdx = 0;
        size_t glyphIndex = 0;
        while (text[strIdx] != '\0') {
            unsigned char code = nextCodePoint(text, strIdx);
            const unsigned char* glyph = getGlyph5x7(code);
            float gx = startX + static_cast<float>(glyphIndex) * advance;
            ++glyphIndex;

            for (int row = 0; row < 7; ++row) {
                unsigned char rowBits = glyph[row];
                if (rowBits == 0) continue;

                for (int col = 0; col < 5; ++col) {
                    if (rowBits & (1 << (4 - col))) {
                        float px = gx + static_cast<float>(col) * pixelSize;
                        float py = startY + static_cast<float>(row) * pixelSize;
                        float gap = pixelSize * 0.08f;
                        pushQuad(
                            px,
                            py,
                            px + pixelSize - gap,
                            py + pixelSize - gap,
                            r, g, b, a
                        );
                    }
                }
            }
        }
    }

    void end() {
        activeBatch = false;
        if (!initialized || vertices.empty() || !program || !vao || !vbo) return;

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, static_cast<GLsizei>(viewportW), static_cast<GLsizei>(viewportH));
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glUseProgram(program);
        glUniform2f(uViewportSizeLoc, viewportW, viewportH);
        glBindVertexArray(vao);

        GLsizei vertCount = static_cast<GLsizei>(vertices.size());

        // Skip redundant VBO upload if the text batch hash is identical to what is already on the GPU!
        if (currentFrameHash != uploadedGpuHash || vertCount != uploadedVertexCount) {
            GLsizeiptr uploadBytes = static_cast<GLsizeiptr>(vertices.size() * sizeof(TextVertex));
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            if (uploadBytes > vboCapacityBytes) {
                vboCapacityBytes = uploadBytes * 2;
                glBufferData(GL_ARRAY_BUFFER, vboCapacityBytes, nullptr, GL_DYNAMIC_DRAW);
            }
            glBufferSubData(GL_ARRAY_BUFFER, 0, uploadBytes, vertices.data());
            glBindBuffer(GL_ARRAY_BUFFER, 0);

            uploadedGpuHash = currentFrameHash;
            uploadedVertexCount = vertCount;
            lastFrameUploadBytes = static_cast<size_t>(uploadBytes);
        }

        glDrawArrays(GL_TRIANGLES, 0, vertCount);

        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        vertices.clear();
    }

    void renderDiagnosticTestOverlay(float w, float h) {
        setViewport(w, h);
        float s = h / 720.0f;
        begin();
        float x = w * 0.5f;
        float y = 110.0f * s;
        float step = 28.0f * s;
        drawText("PARANORMAL", x, y + step * 0.0f, 0.90f * s, 0.95f, 0.98f, 1.0f, 1.0f, TextAlign::Center, true);
        drawText("21ST STREET", x, y + step * 1.0f, 0.80f * s, 0.70f, 0.90f, 1.0f, 1.0f, TextAlign::Center, true);
        drawText("EMF METER | IR THERMOMETER", x, y + step * 2.0f, 0.75f * s, 0.85f, 0.95f, 1.0f, 1.0f, TextAlign::Center, true);
        drawText("TEMPERATURE: 18.6 \xC2\xB0""C", x, y + step * 3.0f, 0.85f * s, 1.00f, 0.72f, 0.25f, 1.0f, TextAlign::Center, true);
        drawText("HOLD | SCAN | INVALID | BATTERY", x, y + step * 4.0f, 0.72f * s, 0.65f, 0.98f, 0.78f, 1.0f, TextAlign::Center, true);
        drawText("0123456789 ABCDEFGHIJKLMNOPQRSTUVWXYZ", x, y + step * 5.0f, 0.68f * s, 0.90f, 0.94f, 0.98f, 1.0f, TextAlign::Center, true);
        end();
    }

    void shutdown() {
        vertices.clear();
        gles::deleteVertexArray(vao);
        gles::deleteBuffer(vbo);
        gles::deleteProgram(program);
        vboCapacityBytes = 0;
        uploadedGpuHash = 0;
        uploadedVertexCount = 0;
        initialized = false;
    }
};

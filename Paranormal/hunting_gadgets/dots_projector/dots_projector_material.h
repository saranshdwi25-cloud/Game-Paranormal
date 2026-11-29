#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include "../../graphics/math3d.h"
#include "../../graphics/openGLES.h"

// Cached material + procedural surface texture for the DOTS unit.
// Texture creation happens once during initialize(), never during rendering.
class DOTSProjectorMaterialLibrary {
    GLuint program=0, bodyTexture=0;
    GLint uMVP=-1, uModel=-1, uCamera=-1, uLightDir=-1, uLightColor=-1;
    GLint uAmbient=-1, uTexture=-1, uPowered=-1;

    static uint32_t hashPixel(uint32_t x,uint32_t y) {
        uint32_t h=x*374761393u+y*668265263u+0xD075A11u;
        h=(h^(h>>13))*1274126177u;
        return h^(h>>16);
    }
    bool createBodyTexture() {
        const int W=128,H=128;
        std::vector<uint8_t> pixels(static_cast<size_t>(W*H*4));
        for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
            const float noise=static_cast<float>(hashPixel(x,y)&255u)/255.0f;
            const float grain=0.91f+0.07f*noise;
            const float seam=(y%32<2 || x%32<2)?0.88f:1.0f;
            const float value=grain*seam;
            const size_t i=static_cast<size_t>((y*W+x)*4);
            pixels[i+0]=static_cast<uint8_t>(std::min(255.0f,210.0f*value));
            pixels[i+1]=static_cast<uint8_t>(std::min(255.0f,218.0f*value));
            pixels[i+2]=static_cast<uint8_t>(std::min(255.0f,226.0f*value));
            pixels[i+3]=255;
        }
        glGenTextures(1,&bodyTexture);
        if(!bodyTexture) return false;
        glBindTexture(GL_TEXTURE_2D,bodyTexture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,0);
        return true;
    }
public:
    bool initialize() {
        if(program && bodyTexture) return true;
        const char* vs=
            "#version 300 es\n"
            "layout(location=0) in vec3 aPosition; layout(location=1) in vec3 aNormal;"
            "layout(location=2) in vec2 aUV; layout(location=3) in vec4 aColor;"
            "uniform mat4 uMVP; uniform mat4 uModel; out vec3 vWorld; out vec3 vNormal;"
            "out vec2 vUV; out vec4 vColor;"
            "void main(){vec4 w=uModel*vec4(aPosition,1.0);vWorld=w.xyz;"
            "vNormal=mat3(uModel)*aNormal;vUV=aUV;vColor=aColor;gl_Position=uMVP*vec4(aPosition,1.0);} ";
        const char* fs=
            "#version 300 es\nprecision mediump float; in vec3 vWorld;in vec3 vNormal;"
            "in vec2 vUV;in vec4 vColor;uniform vec3 uCamera;uniform vec3 uLightDir;"
            "uniform vec3 uLightColor;uniform vec3 uAmbient;uniform sampler2D uBodyTex;"
            "uniform float uPowered;out vec4 fragColor;"
            "void main(){vec3 n=normalize(vNormal);vec3 l=normalize(uLightDir);"
            "float ndl=max(dot(n,l),0.0);vec3 tex=texture(uBodyTex,vUV*2.5).rgb;"
            "vec3 base=vColor.rgb*tex;vec3 c=base*(uAmbient+uLightColor*(0.22+0.78*ndl));"
            "c+=vec3(0.10,1.0,0.28)*vColor.a*uPowered*1.8;"
            "fragColor=vec4(clamp(c,0.0,1.0),1.0);} ";
        const gles::AttribBinding attrs[]={{0,"aPosition"},{1,"aNormal"},{2,"aUV"},{3,"aColor"}};
        program=gles::createProgram(vs,fs,attrs,4,"DOTSProjectorMaterial");
        if(!program) return false;
        uMVP=glGetUniformLocation(program,"uMVP");uModel=glGetUniformLocation(program,"uModel");
        uCamera=glGetUniformLocation(program,"uCamera");uLightDir=glGetUniformLocation(program,"uLightDir");
        uLightColor=glGetUniformLocation(program,"uLightColor");uAmbient=glGetUniformLocation(program,"uAmbient");
        uTexture=glGetUniformLocation(program,"uBodyTex");uPowered=glGetUniformLocation(program,"uPowered");
        if(!createBodyTexture()){shutdown();return false;}
        return true;
    }
    void begin(const Mat4& mvp,const Mat4& model,const Vec3& camera,const Vec3& lightDir,
               const Vec3& lightColor,const Vec3& ambient,bool powered) const {
        glUseProgram(program);
        glUniformMatrix4fv(uMVP,1,GL_FALSE,mvp.m);glUniformMatrix4fv(uModel,1,GL_FALSE,model.m);
        glUniform3f(uCamera,camera.x,camera.y,camera.z);glUniform3f(uLightDir,lightDir.x,lightDir.y,lightDir.z);
        glUniform3f(uLightColor,lightColor.x,lightColor.y,lightColor.z);
        glUniform3f(uAmbient,ambient.x,ambient.y,ambient.z);glUniform1f(uPowered,powered?1.0f:0.0f);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,bodyTexture);glUniform1i(uTexture,0);
    }
    void end() const { glBindTexture(GL_TEXTURE_2D,0);glUseProgram(0); }
    void shutdown(){gles::deleteTexture(bodyTexture);gles::deleteProgram(program);bodyTexture=program=0;}
};

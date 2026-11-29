#pragma once
#include <GLES3/gl3.h>
#include <cmath>
#include "uv_light_sensor.h"
#include "../../graphics/openGLES.h"
#include "../../graphics/math3d.h"

// Cached, world-space procedural handprint decals. The fragment shader shapes
// a palm and five finger marks; the CPU culls them against the UV spotlight.
class UVEvidenceDecalRenderer {
    GLuint program=0, vao=0, vbo=0;
    GLint uMVP=-1;
    static constexpr float kPi=3.14159265359f;
public:
    bool initialize() {
        if(program && vao && vbo) return true;
        const char* vs=
            "#version 300 es\n"
            "layout(location=0) in vec2 aPos; out vec2 vUV; uniform mat4 uMVP;"
            "void main(){vUV=aPos*0.5+0.5;gl_Position=uMVP*vec4(aPos,0.0,1.0);}";
        const char* fs=
            "#version 300 es\n"
            "precision mediump float; in vec2 vUV; out vec4 fragColor;"
            "float oval(vec2 p,vec2 c,vec2 r){vec2 q=(p-c)/r;return 1.0-smoothstep(0.82,1.0,dot(q,q));}"
            "void main(){vec2 p=vUV;float ink=oval(p,vec2(.5,.39),vec2(.19,.22));"
            "ink=max(ink,oval(p,vec2(.5,.69),vec2(.105,.25)));"
            "for(int i=0;i<4;i++){float x=.29+float(i)*.14;"
            "ink=max(ink,oval(p,vec2(x,.79),vec2(.047,.18)));}"
            "ink=max(ink,oval(p,vec2(.25,.48),vec2(.12,.065)));"
            "if(ink<.12) discard;"
            "float ridge=0.72+0.28*sin((p.x+p.y)*115.0)*sin(p.y*170.0);"
            "fragColor=vec4(vec3(.66,.48,1.0)*ridge,0.92*ink);}";
        const gles::AttribBinding attrs[]={{0,"aPos"}};
        program=gles::createProgram(vs,fs,attrs,1,"UVEvidenceDecals");
        if(!program) return false;
        uMVP=glGetUniformLocation(program,"uMVP");
        const float quad[]={-1,-1,1,-1,1,1,-1,-1,1,1,-1,1};
        vao=gles::createVertexArray();
        vbo=gles::createBuffer(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STATIC_DRAW);
        if(!vao||!vbo){shutdown();return false;}
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,2*sizeof(float),nullptr);
        glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER,0);
        return true;
    }

    void render(const UVFingerprintSensor& sensor,const Mat4& viewProj,
                const Vec3& eye,const Vec3& forward,bool enabled) const {
        if(!enabled||!program||!vao) return;
        glUseProgram(program); glBindVertexArray(vao);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
        for(int i=0;i<sensor.getPrintCount();++i) {
            Vec3 pos=sensor.getPrintPosition(i), n=sensor.getPrintNormal(i).normalized();
            Vec3 delta=pos-eye; float d=delta.length();
            if(d<0.2f||d>10.5f) continue;
            Vec3 dir=delta*(1.0f/d);
            if(dot3(forward.normalized(),dir)<0.875f) continue;
            Vec3 right = (std::fabs(n.y)>0.8f) ? Vec3(1,0,0) : Vec3(n.z,0,-n.x).normalized();
            Vec3 up = cross3(n,right).normalized();
            // Push slightly off the wall to avoid z-fighting.
            Vec3 center=pos+n*0.012f;
            Mat4 model=Mat4::identity();
            model.m[0]=right.x*0.17f; model.m[1]=right.y*0.17f; model.m[2]=right.z*0.17f;
            model.m[4]=up.x*0.22f; model.m[5]=up.y*0.22f; model.m[6]=up.z*0.22f;
            model.m[8]=n.x*0.001f; model.m[9]=n.y*0.001f; model.m[10]=n.z*0.001f;
            model.m[12]=center.x; model.m[13]=center.y; model.m[14]=center.z;
            Mat4 mvp=multiply(viewProj,model);
            glUniformMatrix4fv(uMVP,1,GL_FALSE,mvp.m);
            glDrawArrays(GL_TRIANGLES,0,6);
        }
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        glBindVertexArray(0); glUseProgram(0);
    }
    void shutdown(){gles::deleteBuffer(vbo);gles::deleteVertexArray(vao);gles::deleteProgram(program);}
};

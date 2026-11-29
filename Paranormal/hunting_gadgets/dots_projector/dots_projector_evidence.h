#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include "../../graphics/math3d.h"
#include "../../graphics/openGLES.h"
#include "dots_projector_sensor.h"

// One cached point-sprite batch for the projected dots and ghost manifestation.
class DOTSProjectorEvidenceRenderer {
    GLuint program=0,vao=0,vbo=0;
    GLint uVP=-1,uColor=-1,uSize=-1;
    uint32_t uploadedRevision=0;
    GLsizei projectionCount=0,manifestationCount=0;
    size_t capacityBytes=0;
    std::vector<Vec3> uploadPoints;
    static GLuint compile(GLenum type,const char* src){GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){glDeleteShader(s);return 0;}return s;}
public:
    bool initialize(){
        if(program&&vao&&vbo)return true;
        const char* vs="#version 300 es\nprecision highp float;layout(location=0)in vec3 aPos;uniform mat4 uVP;uniform float uSize;void main(){gl_Position=uVP*vec4(aPos,1.0);gl_PointSize=uSize;}";
        const char* fs="#version 300 es\nprecision mediump float;uniform vec4 uColor;out vec4 fragColor;void main(){vec2 p=gl_PointCoord-vec2(.5);float d=dot(p,p);if(d>.25)discard;float a=1.0-smoothstep(.10,.25,d);fragColor=vec4(uColor.rgb,uColor.a*a);}";
        GLuint v=compile(GL_VERTEX_SHADER,vs),f=compile(GL_FRAGMENT_SHADER,fs);if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return false;}
        program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glBindAttribLocation(program,0,"aPos");glLinkProgram(program);glDeleteShader(v);glDeleteShader(f);
        GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok){glDeleteProgram(program);program=0;return false;}
        uVP=glGetUniformLocation(program,"uVP");uColor=glGetUniformLocation(program,"uColor");uSize=glGetUniformLocation(program,"uSize");
        vao=gles::createVertexArray();vbo=gles::createBuffer(GL_ARRAY_BUFFER,0,nullptr,GL_DYNAMIC_DRAW);if(!vao||!vbo){shutdown();return false;}
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vec3),nullptr);glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);
        uploadPoints.reserve(96);return true;
    }
    void render(const DOTSProjectorSensor& sensor,const Mat4& vp){
        if(!program||!vao||!sensor.isOn())return;
        if(uploadedRevision!=sensor.getRevision()){
            uploadPoints.clear();const auto& p=sensor.getProjectionPoints();const auto& g=sensor.getManifestationPoints();
            uploadPoints.insert(uploadPoints.end(),p.begin(),p.end());projectionCount=(GLsizei)p.size();
            uploadPoints.insert(uploadPoints.end(),g.begin(),g.end());manifestationCount=(GLsizei)g.size();
            const size_t bytes=uploadPoints.size()*sizeof(Vec3);glBindBuffer(GL_ARRAY_BUFFER,vbo);
            if(bytes>capacityBytes){glBufferData(GL_ARRAY_BUFFER,bytes,uploadPoints.empty()?nullptr:uploadPoints.data(),GL_DYNAMIC_DRAW);capacityBytes=bytes;}
            else if(bytes)glBufferSubData(GL_ARRAY_BUFFER,0,bytes,uploadPoints.data());
            glBindBuffer(GL_ARRAY_BUFFER,0);uploadedRevision=sensor.getRevision();
        }
        if(projectionCount+manifestationCount==0)return;
        glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
        glDepthMask(GL_FALSE);glUseProgram(program);glUniformMatrix4fv(uVP,1,GL_FALSE,vp.m);glBindVertexArray(vao);
        // Wide soft halo makes the dots readable in dark rooms; a sharp core
        // keeps each projected point clearly identifiable on Mali tile GPUs.
        if(projectionCount){
            glUniform4f(uColor,0.12f,1.0f,0.30f,0.20f);glUniform1f(uSize,10.0f);glDrawArrays(GL_POINTS,0,projectionCount);
            glUniform4f(uColor,0.28f,1.0f,0.42f,0.96f);glUniform1f(uSize,5.5f);glDrawArrays(GL_POINTS,0,projectionCount);
        }
        if(manifestationCount){
            glUniform4f(uColor,0.36f,1.0f,0.62f,0.30f);glUniform1f(uSize,12.0f);glDrawArrays(GL_POINTS,projectionCount,manifestationCount);
            glUniform4f(uColor,0.72f,1.0f,0.82f,1.0f);glUniform1f(uSize,7.0f);glDrawArrays(GL_POINTS,projectionCount,manifestationCount);
        }
        glBindVertexArray(0);glUseProgram(0);glDepthMask(GL_TRUE);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDisable(GL_BLEND);
    }
    void shutdown(){gles::deleteBuffer(vbo);gles::deleteVertexArray(vao);gles::deleteProgram(program);vbo=vao=program=0;capacityBytes=0;uploadedRevision=0;uploadPoints.clear();}
};

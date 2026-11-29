#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include "../../graphics/math3d.h"
#include "../../graphics/openGLES.h"
#include "../../graphics/lighting.h"
#include "dots_projector_material.h"

struct DOTSProjectorVertex { float px,py,pz,nx,ny,nz,u,v,r,g,b,a; };

// Indexed, reusable low-poly model: rugged enclosure, raised bezel, three
// emitter cups/lenses, status button, side rails, fasteners and rear vents.
class DOTSProjectorBodyMesh {
    GLuint vao=0,vbo=0,ibo=0;
    GLsizei indexCount=0;
    static void quad(std::vector<DOTSProjectorVertex>& v,std::vector<unsigned short>& ix,
                     const Vec3& a,const Vec3& b,const Vec3& c,const Vec3& d,const Vec3& n,
                     const Vec4& color) {
        const unsigned short k=static_cast<unsigned short>(v.size());
        const Vec3 p[4]={a,b,c,d};const float uv[4][2]={{0,0},{1,0},{1,1},{0,1}};
        for(int i=0;i<4;++i)v.push_back({p[i].x,p[i].y,p[i].z,n.x,n.y,n.z,uv[i][0],uv[i][1],color.x,color.y,color.z,color.w});
        const unsigned short inds[6]={k,(unsigned short)(k+1),(unsigned short)(k+2),k,(unsigned short)(k+2),(unsigned short)(k+3)};
        ix.insert(ix.end(),inds,inds+6);
    }
    static void box(std::vector<DOTSProjectorVertex>& v,std::vector<unsigned short>& ix,
                    float cx,float cy,float cz,float hx,float hy,float hz,const Vec4& c) {
        const float x0=cx-hx,x1=cx+hx,y0=cy-hy,y1=cy+hy,z0=cz-hz,z1=cz+hz;
        quad(v,ix,Vec3(x0,y0,z1),Vec3(x1,y0,z1),Vec3(x1,y1,z1),Vec3(x0,y1,z1),Vec3(0,0,1),c);
        quad(v,ix,Vec3(x1,y0,z0),Vec3(x0,y0,z0),Vec3(x0,y1,z0),Vec3(x1,y1,z0),Vec3(0,0,-1),c);
        quad(v,ix,Vec3(x1,y0,z1),Vec3(x1,y0,z0),Vec3(x1,y1,z0),Vec3(x1,y1,z1),Vec3(1,0,0),c);
        quad(v,ix,Vec3(x0,y0,z0),Vec3(x0,y0,z1),Vec3(x0,y1,z1),Vec3(x0,y1,z0),Vec3(-1,0,0),c);
        quad(v,ix,Vec3(x0,y1,z1),Vec3(x1,y1,z1),Vec3(x1,y1,z0),Vec3(x0,y1,z0),Vec3(0,1,0),c);
        quad(v,ix,Vec3(x0,y0,z0),Vec3(x1,y0,z0),Vec3(x1,y0,z1),Vec3(x0,y0,z1),Vec3(0,-1,0),c);
    }
    static void cylinderZ(std::vector<DOTSProjectorVertex>& v,std::vector<unsigned short>& ix,
                          float cx,float cy,float z0,float z1,float radius,int segments,const Vec4& c) {
        const float tau=6.28318530718f;
        for(int i=0;i<segments;++i){
            float a0=tau*i/segments,a1=tau*(i+1)/segments;
            Vec3 n0(std::cos(a0),std::sin(a0),0),n1(std::cos(a1),std::sin(a1),0);
            Vec3 p0(cx+n0.x*radius,cy+n0.y*radius,z0),p1(cx+n1.x*radius,cy+n1.y*radius,z0);
            Vec3 p2(cx+n1.x*radius,cy+n1.y*radius,z1),p3(cx+n0.x*radius,cy+n0.y*radius,z1);
            quad(v,ix,p0,p1,p2,p3,Vec3((n0.x+n1.x)*0.5f,(n0.y+n1.y)*0.5f,0),c);
            const unsigned short k=static_cast<unsigned short>(v.size());
            v.push_back({cx,cy,z1,0,0,1,0.5f,0.5f,c.x,c.y,c.z,c.w});
            v.push_back({p3.x,p3.y,z1,0,0,1,0,0,c.x,c.y,c.z,c.w});
            v.push_back({p2.x,p2.y,z1,0,0,1,1,0,c.x,c.y,c.z,c.w});
            ix.insert(ix.end(),{k,(unsigned short)(k+1),(unsigned short)(k+2)});
        }
    }
public:
    bool initialize(){
        if(vao&&vbo&&ibo)return true;
        std::vector<DOTSProjectorVertex> v;std::vector<unsigned short> ix;
        v.reserve(1200);ix.reserve(1800);
        const Vec4 shell(0.105f,0.125f,0.145f,0.0f),rubber(0.035f,0.045f,0.052f,0.0f);
        const Vec4 trim(0.28f,0.31f,0.33f,0.0f),green(0.18f,0.82f,0.30f,1.0f);
        box(v,ix,0,0,0,0.205f,0.052f,0.145f,shell);
        box(v,ix,0,0.055f,0,0.174f,0.009f,0.121f,rubber);
        // Recessed front face and raised perimeter rails.
        box(v,ix,0,0,0.148f,0.164f,0.035f,0.008f,rubber);
        box(v,ix,-0.187f,0,0,0.012f,0.061f,0.153f,trim);
        box(v,ix, 0.187f,0,0,0.012f,0.061f,0.153f,trim);
        // Three emitter barrels with metallic collars and green glass lenses.
        for(int i=-1;i<=1;++i){float x=static_cast<float>(i)*0.105f;
            cylinderZ(v,ix,x,0.006f,0.151f,0.166f,0.031f,20,trim);
            cylinderZ(v,ix,x,0.006f,0.166f,0.169f,0.024f,20,green);
            cylinderZ(v,ix,x,0.006f,0.169f,0.1705f,0.014f,16,Vec4(0.35f,1.0f,0.48f,1.0f));
        }
        // Power/status switch and small engraved control panel.
        box(v,ix,-0.145f,-0.028f,0.151f,0.023f,0.012f,0.006f,trim);
        cylinderZ(v,ix,-0.145f,-0.028f,0.157f,0.164f,0.009f,12,Vec4(0.18f,0.85f,0.32f,1.0f));
        box(v,ix,0.105f,-0.026f,0.151f,0.035f,0.010f,0.005f,rubber);
        // Grip ribs and rear cooling slots.
        for(int i=0;i<7;++i){float x=-0.12f+i*0.04f;box(v,ix,x,-0.055f,0,0.006f,0.004f,0.105f,rubber);}
        for(int i=0;i<5;++i){float x=-0.08f+i*0.04f;box(v,ix,x,0.058f,-0.08f,0.010f,0.002f,0.035f,rubber);}
        // Corner fasteners.
        for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2)
            cylinderZ(v,ix,sx*0.164f,sy*0.034f,0.153f,0.157f,0.006f,8,trim);
        vao=gles::createVertexArray();if(!vao)return false;
        glBindVertexArray(vao);
        vbo=gles::createBuffer(GL_ARRAY_BUFFER,(GLsizeiptr)(v.size()*sizeof(DOTSProjectorVertex)),v.data(),GL_STATIC_DRAW);
        ibo=gles::createBuffer(GL_ELEMENT_ARRAY_BUFFER,(GLsizeiptr)(ix.size()*sizeof(unsigned short)),ix.data(),GL_STATIC_DRAW);
        if(!vbo||!ibo){shutdown();return false;}
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(DOTSProjectorVertex),(void*)0);
        glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(DOTSProjectorVertex),(void*)(3*sizeof(float)));
        glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(DOTSProjectorVertex),(void*)(6*sizeof(float)));
        glEnableVertexAttribArray(3);glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(DOTSProjectorVertex),(void*)(8*sizeof(float)));
        glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);indexCount=(GLsizei)ix.size();return true;
    }
    void render(const DOTSProjectorMaterialLibrary& material,const Mat4& vp,const Mat4& model,
                const Vec3& camera,const LightingSystem& light,bool powered)const{
        if(!vao||!indexCount)return;Mat4 mvp=multiply(vp,model);
        material.begin(mvp,model,camera,light.lightDirection,light.lightColor,light.ambientColor,powered);
        glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,indexCount,GL_UNSIGNED_SHORT,nullptr);
        glBindVertexArray(0);material.end();
    }
    void shutdown(){gles::deleteBuffer(ibo);gles::deleteBuffer(vbo);gles::deleteVertexArray(vao);indexCount=0;}
};

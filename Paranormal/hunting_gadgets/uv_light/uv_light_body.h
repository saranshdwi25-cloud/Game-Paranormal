#pragma once
#include <GLES3/gl3.h>
#include <vector>
#include <cmath>
#include "../../graphics/math3d.h"
#include "../../graphics/openGLES.h"
#include "../../graphics/lighting.h"
#include "uv_light_material.h"

struct UVLightVertex { float px,py,pz,nx,ny,nz,u,v; };

// Procedural, indexed low-poly industrial UV torch mesh.
// Separate from the controller so geometry is uploaded once and reused.
class UVLightBodyMesh {
private:
    GLuint vao = 0, vbo = 0, ibo = 0;
    GLsizei indexCount = 0;

    static void appendQuad(std::vector<UVLightVertex>& v, std::vector<unsigned short>& ix,
        const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& n) {
        unsigned short base = static_cast<unsigned short>(v.size());
        v.push_back({a.x,a.y,a.z,n.x,n.y,n.z,0,0});
        v.push_back({b.x,b.y,b.z,n.x,n.y,n.z,1,0});
        v.push_back({c.x,c.y,c.z,n.x,n.y,n.z,1,1});
        v.push_back({d.x,d.y,d.z,n.x,n.y,n.z,0,1});
        ix.insert(ix.end(), {static_cast<unsigned short>(base), static_cast<unsigned short>(base+1),
                             static_cast<unsigned short>(base+2), static_cast<unsigned short>(base),
                             static_cast<unsigned short>(base+2), static_cast<unsigned short>(base+3)});
    }

    static void appendBox(std::vector<UVLightVertex>& v, std::vector<unsigned short>& ix,
        float cx,float cy,float cz,float hx,float hy,float hz) {
        float x0=cx-hx,x1=cx+hx,y0=cy-hy,y1=cy+hy,z0=cz-hz,z1=cz+hz;
        appendQuad(v,ix,Vec3(x0,y0,z1),Vec3(x1,y0,z1),Vec3(x1,y1,z1),Vec3(x0,y1,z1),Vec3(0,0,1));
        appendQuad(v,ix,Vec3(x1,y0,z0),Vec3(x0,y0,z0),Vec3(x0,y1,z0),Vec3(x1,y1,z0),Vec3(0,0,-1));
        appendQuad(v,ix,Vec3(x1,y0,z1),Vec3(x1,y0,z0),Vec3(x1,y1,z0),Vec3(x1,y1,z1),Vec3(1,0,0));
        appendQuad(v,ix,Vec3(x0,y0,z0),Vec3(x0,y0,z1),Vec3(x0,y1,z1),Vec3(x0,y1,z0),Vec3(-1,0,0));
        appendQuad(v,ix,Vec3(x0,y1,z1),Vec3(x1,y1,z1),Vec3(x1,y1,z0),Vec3(x0,y1,z0),Vec3(0,1,0));
        appendQuad(v,ix,Vec3(x0,y0,z0),Vec3(x1,y0,z0),Vec3(x1,y0,z1),Vec3(x0,y0,z1),Vec3(0,-1,0));
    }

    static void appendCylinderY(std::vector<UVLightVertex>& v, std::vector<unsigned short>& ix,
        float y0,float y1,float radius,int segments) {
        const float tau=6.28318530718f;
        for(int i=0;i<segments;++i) {
            float a0=tau*i/segments, a1=tau*(i+1)/segments;
            Vec3 n0(std::cos(a0),0,std::sin(a0)), n1(std::cos(a1),0,std::sin(a1));
            Vec3 p0(n0.x*radius,y0,n0.z*radius), p1(n1.x*radius,y0,n1.z*radius);
            Vec3 p2(n1.x*radius,y1,n1.z*radius), p3(n0.x*radius,y1,n0.z*radius);
            appendQuad(v,ix,p0,p1,p2,p3,Vec3((n0.x+n1.x)*0.5f,0,(n0.z+n1.z)*0.5f));
        }
    }

    static void appendDiskY(std::vector<UVLightVertex>& v,std::vector<unsigned short>& ix,
        float y,float radius,int segments,bool top) {
        unsigned short center=static_cast<unsigned short>(v.size());
        Vec3 normal(0.0f,top?1.0f:-1.0f,0.0f);
        v.push_back({0.0f,y,0.0f,normal.x,normal.y,normal.z,0.5f,0.5f});
        const float tau=6.28318530718f;
        for(int i=0;i<=segments;++i) {
            float a=tau*static_cast<float>(i)/static_cast<float>(segments);
            float x=std::cos(a)*radius,z=std::sin(a)*radius;
            v.push_back({x,y,z,normal.x,normal.y,normal.z,0.5f+0.5f*std::cos(a),0.5f+0.5f*std::sin(a)});
        }
        for(int i=0;i<segments;++i) {
            unsigned short a=static_cast<unsigned short>(center+1+i);
            unsigned short b=static_cast<unsigned short>(center+2+i);
            if(top) ix.insert(ix.end(),{center,a,b});
            else ix.insert(ix.end(),{center,b,a});
        }
    }

public:
    bool initialize() {
        if (vao && vbo && ibo) return true;
        std::vector<UVLightVertex> verts;
        std::vector<unsigned short> indices;
        verts.reserve(512); indices.reserve(768);

        // Main textured grip tube, front head, bezel, tail cap and side switch.
        appendCylinderY(verts,indices,-0.075f,0.055f,0.020f,20);
        appendCylinderY(verts,indices,0.045f,0.090f,0.029f,24);
        appendCylinderY(verts,indices,0.086f,0.098f,0.031f,24);
        appendDiskY(verts,indices,0.099f,0.024f,24,true); // recessed UV LED lens
        appendCylinderY(verts,indices,-0.087f,-0.073f,0.022f,20);
        appendBox(verts,indices,0.020f,-0.005f,0.018f,0.007f,0.012f,0.004f);
        appendBox(verts,indices,0.0f,0.035f,-0.020f,0.013f,0.010f,0.002f);

        // Machined bezel steps, knurled grip ribs, tail collar and lens retaining rings.
        appendCylinderY(verts,indices,0.070f,0.076f,0.0325f,32);
        appendCylinderY(verts,indices,0.078f,0.083f,0.0330f,32);
        appendCylinderY(verts,indices,0.084f,0.090f,0.0318f,32);
        appendCylinderY(verts,indices,0.092f,0.096f,0.0305f,32);
        appendCylinderY(verts,indices,-0.058f,-0.052f,0.0215f,24);
        appendCylinderY(verts,indices,-0.066f,-0.061f,0.0228f,24);
        appendCylinderY(verts,indices,-0.082f,-0.078f,0.0232f,24);
        // Raised grip bands are geometry, not per-frame procedural work.
        for(int rib=0; rib<9; ++rib) {
            float y=-0.047f+static_cast<float>(rib)*0.0105f;
            appendCylinderY(verts,indices,y,y+0.0018f,0.0208f,20);
        }
        // Small side screws and a raised switch bezel.
        appendBox(verts,indices,0.027f,0.018f,0.000f,0.0022f,0.0022f,0.0022f);
        appendBox(verts,indices,0.027f,-0.035f,0.000f,0.0022f,0.0022f,0.0022f);
        appendBox(verts,indices,0.020f,0.035f,0.018f,0.009f,0.014f,0.006f);

        vao=gles::createVertexArray();
        if(!vao) return false;
        glBindVertexArray(vao);
        vbo=gles::createBuffer(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(verts.size()*sizeof(UVLightVertex)),verts.data(),GL_STATIC_DRAW);
        ibo=gles::createBuffer(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(indices.size()*sizeof(unsigned short)),indices.data(),GL_STATIC_DRAW);
        if(!vbo || !ibo) { shutdown(); return false; }
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(UVLightVertex),reinterpret_cast<const void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(UVLightVertex),reinterpret_cast<const void*>(3*sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(UVLightVertex),reinterpret_cast<const void*>(6*sizeof(float)));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER,0);
        indexCount=static_cast<GLsizei>(indices.size());
        return true;
    }

    void render(const UVLightMaterialLibrary& material,const Mat4& mvp,const Mat4& model,
        const Vec3& camera,const LightingSystem& lighting,bool uvOn) const {
        if(!vao || !indexCount) return;
        material.begin(mvp,model,camera,lighting.lightDirection,lighting.lightColor,lighting.ambientColor,uvOn);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES,indexCount,GL_UNSIGNED_SHORT,nullptr);
        glBindVertexArray(0);
        material.end();
    }

    void shutdown() {
        gles::deleteBuffer(ibo); gles::deleteBuffer(vbo); gles::deleteVertexArray(vao);
        indexCount=0;
    }
};

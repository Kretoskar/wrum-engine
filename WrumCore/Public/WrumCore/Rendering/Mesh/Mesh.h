#pragma once
#include "WrumCore/Rendering/Vertex.h"
#include <vector>

#include "WrumCore/Math/Mat4.h"
#include "WrumCore/Rendering/VertexArrayObject.h"


namespace Wrum
{
    struct Mesh
    {
        void Bind();
        void Init(Wrum::Vertices&& vertices, std::vector<u32>&& indices, u32 usage = GL_STATIC_DRAW);
        void UploadPositionsAndNormals() const { _vbo.UpdatePositionsAndNormals(Vertices); }
        void BindInstanceTransforms(const std::vector<Mat4>& transforms);
        
        Wrum::Vertices Vertices;
        std::vector<u32> Indices;

    private:
        VertexArrayObject _vao;
        VertexBufferObject _vbo;
        u32 _instanceVbo {};
    };
}

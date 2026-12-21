#pragma once

#include <glad/glad.h>

#include "WrumCore/Rendering/Vertex.h"

namespace Wrum
{
    class VertexBufferObject
    {
    public:
        VertexBufferObject() = default;
        VertexBufferObject(const float* vertices, long long size);
        VertexBufferObject(const Vertices& vertices);
        VertexBufferObject(const SimpleVertices& vertices);
        void Init(const float* vertices, long long size, u32 usage = GL_STATIC_DRAW);
        void Init(const Vertices& vertices, u32 usage = GL_STATIC_DRAW);
        void Init(const SimpleVertices& vertices);
        void UpdatePositionsAndNormals(const Vertices& vertices) const;

        void Bind() const;
        void Delete();

        u32 GetId() const { return _id; }

    private:
        u32 _id {};
        size_t _vertexCount {};
    };
}

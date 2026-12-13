#include <cmath>

#include <cstring>

#include "Modeling/Mesh.h"

#include <utility>

#include "Shared/Logger.h"
#include "Shared/Assertion.h"

uint32_t Mesh::GetFaceCount() const
{
    switch (GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        AssertOrWarnCall(false, return 0, "This geometry type is not made of faces.")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        AssertOrWarnCall(false, return 0,  "PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported, unimplemented.")
        
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
        return static_cast<unsigned>( m_positions.size() > 2ul ? m_positions.size() - 2ull : 0);
    case QUAD_STRIP:
        return static_cast<unsigned>( m_positions.size() > 3ul ? m_positions.size() - 3ull : 0);
    case TRIANGLES:
        return static_cast<unsigned>(m_positions.size() / 3ul);
    case QUADS:
        return static_cast<unsigned>(m_positions.size() / 4ul);
        
    case _Count:
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported face type")
    }
}

uint32_t Mesh::FaceIndex(Mesh::VertexType FaceType, uint32_t FirstVertexIndex)
{
    switch (FaceType)
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")

    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")

    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case QUAD_STRIP:
        return FirstVertexIndex;

    case TRIANGLES:
        return FirstVertexIndex / 3;

    case QUADS:
        return FirstVertexIndex / 4;

    case _Count:
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

uint32_t Mesh::FaceVertexIncrement(Mesh::VertexType FaceType)
{
    switch (FaceType)
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")
        
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case QUAD_STRIP:
        return 1;
        
    case TRIANGLES:
        return 3;

    case QUADS:
        return 4;

    case _Count:
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

uint32_t Mesh::GetVertexCount() const
{
    if (IsIndexedMesh())
        return m_indexes.size();
    return m_positions.size();
}

void Mesh::BeginMesh(VertexType meshType)
{
    AssertOrError(meshType != 0, "Invalid GL Mesh Type")
    m_mesh_type = meshType;
    
    bIsInEditMode = true;
    Clear();
}

void Mesh::EditMesh()
{
    AssertOrWarnCall(!bIsInEditMode, return, "Attempted to edit a mesh that is already in edit mode.")
    bIsInEditMode = true;
}

void Mesh::AddVertexPosition(const Math::Point3f& p)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")

    m_positions.push_back(p);
}

void Mesh::AddVertexPositions(std::span<const Math::Point3f> ps)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    
    size_t CurrentSize = m_positions.size();
    m_positions.resize(m_positions.size() + ps.size());
    std::memcpy(&(m_positions[CurrentSize]), ps.data(), ps.size() * sizeof(Math::Point3f)); 
}

void Mesh::AddVertexNormal(const Math::Vector3f& n)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")

    m_normals.push_back(n);
}

void Mesh::AddVertexNormals(std::span<const Math::Vector3f> ns)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    
    size_t CurrentSize = m_normals.size();
    m_normals.resize(m_normals.size() + ns.size());
    std::memcpy(&(m_normals[CurrentSize]), ns.data(), ns.size() * sizeof(Math::Vector3f)); 
}

void Mesh::AddVertexTextureCoordinate(const Math::Vector2f& uv)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")

    m_texture_coordinates.push_back(uv);
}

void Mesh::AddVertexTextureCoordinates(std::span<const Math::Vector2f> uvs)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    
    size_t CurrentSize = m_texture_coordinates.size();
    m_texture_coordinates.resize(m_texture_coordinates.size() + uvs.size());
    std::memcpy(&(m_texture_coordinates[CurrentSize]), uvs.data(), uvs.size() * sizeof(Math::Vector2f)); 
}

void Mesh::AddVertexGroup(unsigned first, unsigned count)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")

    m_vertex_group.push_back({{}, first, {}, count});
}

void Mesh::AddVertexPolygonIndex(unsigned index)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")

    m_indexes.push_back(index);
}

void Mesh::AddVertexPolygonIndexes(std::span<const unsigned int> indexes)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    
    size_t CurrentSize = m_indexes.size();
    m_indexes.resize(m_indexes.size() + indexes.size());
    std::memcpy(&(m_indexes[CurrentSize]), indexes.data(), indexes.size() * sizeof(unsigned int)); 
}

void Mesh::SetVertexPosition(unsigned i, const Math::Point3f& p)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    AssertOrError(i < m_positions.size(), "Vertex index out of range.")
    
    m_positions[i] = p;
}

void Mesh::SetVertexNormal(unsigned i, const Math::Vector3f& n)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    AssertOrError(i < m_normals.size(), "Vertex index out of range.")

    m_normals[i] = n;
}

void Mesh::SetVertexTextureCoordinate(unsigned i, const Math::Vector2f& uv)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    AssertOrError(i < m_texture_coordinates.size(), "Vertex index out of range.")

    m_texture_coordinates[i] = uv;
}

void Mesh::SetVertexPolygonIndex(unsigned i, unsigned index)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    AssertOrError(i < m_indexes.size(), "Index out of range.")

    m_indexes[i] = index;
}

void Mesh::SetVertexGroup(unsigned i, unsigned first, unsigned count)
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.")
    AssertOrError(i < m_vertex_group.size(), "Vertex group index out of range.")

    m_vertex_group[i].FirstVertex = first;
    m_vertex_group[i].VertexCount = count;
}

void Mesh::GenerateNormals()
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.");

    //TODO complete normal generation implementation
    
    switch (m_mesh_type)
    {
    case TRIANGLES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
        {
            // Ensure the size is right
            m_normals.resize(m_positions.size());
            
            Faces faces(*this);
            
            for (Face face : faces)
            {
                Vertex va = face[0];
                Vertex vb = face[1];
                Vertex vc = face[1];
                
                Math::Point3f a = va.Position();
                Math::Point3f b = vb.Position();
                Math::Point3f c = vc.Position();

                //TODO check triangle position order regarding cross product
                Math::Vector3f ab = b - a;
                Math::Vector3f ac = c - a;
                va.Normal() = Math::Normalize(Math::Cross(ab, ac));
            
                Math::Vector3f ba = a - b;
                Math::Vector3f bc = c - b;
                vb.Normal() = Math::Normalize(Math::Cross(ba, bc));

                Math::Vector3f cb = b - c;
                Math::Vector3f ca = a - c;
                vc.Normal() = Math::Normalize(Math::Cross(cb, ca));

                //todo implement soft normal calculation from laplacian
        
            }
        }
        break;
        
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
    case QUADS:
    case QUAD_STRIP:
    case PATCHES:
    case _Count:
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported geometry type for normal generation");
    }
}

Math::Vector3f GenerateVertexTangentForTriangle(
    const Math::Vector3f &P0,
    const Math::Vector3f &P1,
    const Math::Vector3f &P2,
    const Math::Vector2f &UVP0,
    const Math::Vector2f &UVP1,
    const Math::Vector2f &UVP2
    )
{
    Math::Vector3f ab = P1 - P0;
    Math::Vector3f ac = P2 - P0;

    Math::Vector2f deltaUV1 = UVP1 - UVP0;
    Math::Vector2f deltaUV2 = UVP2 - UVP0;

    float det = deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y;
    if (abs(det) < 0.0001f) return Math::Vector3f(0.0f, 0.0f, 0.0f);
    
    float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
    
    Math::Vector3f t;
    t.x = f * (deltaUV2.y * ab.x - deltaUV1.y * ac.x);
    t.y = f * (deltaUV2.y * ab.y - deltaUV1.y * ac.y);
    t.z = f * (deltaUV2.y * ab.z - deltaUV1.y * ac.z);
    
    t = Normalize(t);
    return t;
}

void Mesh::GenerateTangents()
{
    if(m_normals.empty()) return;
    
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.");

    AssertOrWarnCall(m_tangents.empty(), return;, "Tangents already exists, clear tangents before trying to generate them.")

    switch (GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        EngineLoggerError("Cannot generate tangents for mesh as this surface type is not made of faces.");
        m_tangents.resize(m_normals.size());
        for (size_t i = 0; i < m_normals.size(); ++i)
        {
            m_tangents[i] = {0,0,0};
        }
        break;
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        EngineLoggerError("Cannot generate tangents for mesh, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for tangent generation.");
        m_tangents.resize(m_normals.size());
        for (size_t i = 0; i < m_normals.size(); ++i)
        {
            m_tangents[i] = {0,0,0};
        }
        break;
        
    case TRIANGLE_FAN:
    case TRIANGLE_STRIP:
    case TRIANGLES:
        m_tangents.resize(m_normals.size());
        for (size_t i = 0; i < m_normals.size(); ++i)
        {
            m_tangents[i] = {0,0,0};
        }
        
        {
            // Accumulate face tangents into the vertices
            if (false && !m_texture_coordinates.empty())
            {
                Faces faces(*this);
                for (auto face : faces)
                {
                    Math::Vector3f a = face[0].Position();
                    Math::Vector3f b = face[1].Position();
                    Math::Vector3f c = face[2].Position();

                    Math::Vector2f UVA = face[0].TextureCoordinate();
                    Math::Vector2f UVB = face[1].TextureCoordinate();
                    Math::Vector2f UVC = face[2].TextureCoordinate();

                    Math::Vector3f Tangent = GenerateVertexTangentForTriangle(a, b, c, UVA, UVB, UVC);
                    face[0].Tangent() += Tangent;
                    face[1].Tangent() += Tangent;
                    face[2].Tangent() += Tangent;
                }
            }
        
            // Orthogonalize and Normalize
            for (size_t i = 0; i < m_tangents.size(); ++i)
            {
                Math::Vector3f& n = m_normals[i];
                Math::Vector3f& t = m_tangents[i];
                
                // If a vertex had no valid triangles attached, give it a fallback tangent
                if (t.x == 0.0f && t.y == 0.0f && t.z == 0.0f) 
                {
                    Math::Vector3f refAxis = (std::abs(n.y) < 0.9f) ? Math::Vector3f(0, 1, 0) : Math::Vector3f(0, 0, 1);
                    t = refAxis;
                }
                
                // Gram-Schmidt orthogonalization: t = t - n * dot(n, t)
                float dotNT = (n.x * t.x) + (n.y * t.y) + (n.z * t.z);
                t.x -= n.x * dotNT;
                t.y -= n.y * dotNT;
                t.z -= n.z * dotNT;
                t = Normalize(t);
            }
        }
        break;
        
    case QUADS:
    case QUAD_STRIP:
        m_tangents.resize(m_normals.size());
        
        {
            Faces faces(*this);
            for (auto face : faces)
            {
                Math::Vector3f a = face[0].Position();
                Math::Vector3f b = face[1].Position();
                Math::Vector3f c = face[2].Position();
                Math::Vector3f d = face[3].Position();

                Math::Vector2f UVA = face[0].TextureCoordinate();
                Math::Vector2f UVB = face[1].TextureCoordinate();
                Math::Vector2f UVC = face[2].TextureCoordinate();
                Math::Vector2f UVD = face[3].TextureCoordinate();

                //First triangle
                face[0].Tangent() = GenerateVertexTangentForTriangle(a, b, c, UVA, UVB, UVC);
                face[1].Tangent() = GenerateVertexTangentForTriangle(b, c, a, UVB, UVC, UVA);
                face[2].Tangent() = GenerateVertexTangentForTriangle(c, a, b, UVC, UVA, UVB);

                //Second triangle
                face[3].Tangent() = GenerateVertexTangentForTriangle(d, b, a, UVD, UVB, UVA);
            }
        }
        break;
        
    default: UNREACHABLE;
    }
}

void Mesh::ClearTangents()
{
    AssertOrError(bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.");
    m_tangents.clear();
}

Math::Point3f& Mesh::Vertex::Position()
{
    AssertOrError(m_MeshReference->bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.");
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_positions[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_positions[m_Vertex];
}

const Math::Point3f& Mesh::Vertex::Position() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_positions[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_positions[m_Vertex];
}

Math::Vector3f& Mesh::Vertex::Normal()
{
    AssertOrError(m_MeshReference->bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.");
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_normals[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_normals[m_Vertex];
}

const Math::Vector3f& Mesh::Vertex::Normal() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_normals[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_normals[m_Vertex];
}

Math::Vector3f& Mesh::Vertex::Tangent()
{
    AssertOrError(m_MeshReference->bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.");
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_tangents[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_tangents[m_Vertex];
}

const Math::Vector3f& Mesh::Vertex::Tangent() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_tangents[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_tangents[m_Vertex];
}

Math::Vector2f& Mesh::Vertex::TextureCoordinate()
{
    AssertOrError(m_MeshReference->bIsInEditMode, "Attempted to edit a mesh that is not in edit mode.");
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_texture_coordinates[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_texture_coordinates[m_Vertex];
}

const Math::Vector2f& Mesh::Vertex::TextureCoordinate() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_texture_coordinates[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_texture_coordinates[m_Vertex];
}

const Math::Point3f& Mesh::ConstVertex::Position() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_positions[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_positions[m_Vertex];
}

const Math::Vector3f& Mesh::ConstVertex::Normal() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_normals[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_normals[m_Vertex];
}

const Math::Vector3f& Mesh::ConstVertex::Tangent() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_tangents[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_tangents[m_Vertex];
}

const Math::Vector2f& Mesh::ConstVertex::TextureCoordinate() const
{
    if (m_MeshReference->IsIndexedMesh())
        return m_MeshReference->m_texture_coordinates[m_MeshReference->m_indexes[m_Vertex]];
    return m_MeshReference->m_texture_coordinates[m_Vertex];
}

Mesh::Vertex Mesh::Face::GetVertex(uint8_t index)
{
    AssertFaceReadable(index);
    if(m_MeshReference->GetMeshType() == TRIANGLE_FAN && index == 0)
        return Vertex(*m_MeshReference, 0);
    return Vertex(*m_MeshReference, m_FirstVertex + index);
}

Mesh::ConstVertex Mesh::Face::GetVertex(uint8_t index) const
{
    AssertFaceReadable(index);
    if(m_MeshReference->GetMeshType() == TRIANGLE_FAN && index == 0)
        return ConstVertex(*m_MeshReference, 0);
    return ConstVertex(*m_MeshReference, m_FirstVertex + index);
}

Mesh::Vertex::iterator Mesh::Face::begin()
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")
        
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case QUAD_STRIP:
    case TRIANGLES:
    case QUADS:
        return Vertex::iterator(*m_MeshReference, m_FirstVertex);
        
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }

    AssertOrError(false, "Cannot iterate on faces. Unimplemented geometry type.")
}

Mesh::ConstVertex::iterator Mesh::Face::begin() const
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")
        
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case QUAD_STRIP:
    case TRIANGLES:
    case QUADS:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex);
        
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

Mesh::Vertex::iterator Mesh::Face::end()
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")
        
    case TRIANGLES:
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
        return Vertex::iterator(*m_MeshReference, m_FirstVertex + 3);
        
    case QUADS:
    case QUAD_STRIP:
        return Vertex::iterator(*m_MeshReference, m_FirstVertex + 4);
        
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

Mesh::ConstVertex::iterator Mesh::Face::end() const
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")
        
    case TRIANGLES:
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex + 3);
        
    case QUADS:
    case QUAD_STRIP:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex + 4);
        
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

Mesh::Vertex::iterator Mesh::Face::last()
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")
        
    case TRIANGLES:
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
        return Vertex::iterator(*m_MeshReference, m_FirstVertex + 2);

    case QUADS:
    case QUAD_STRIP:
        return Vertex::iterator(*m_MeshReference, m_FirstVertex + 3);
        
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

void Mesh::Face::AssertFaceReadable(uint8_t vertex) const
{
    AssertOrError(IsValid(), "Tried to iterate or access a mesh from an invalid iterator")
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot access face vertex. This geometry type is not made of faces")
        
    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot access face vertex. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration")
        
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case TRIANGLES:
        AssertOrErrorF(vertex < 3, "Cannot access triangle vertex number %u. A quad is only made of 4 vertices", vertex)
        break;

    case QUAD_STRIP:
    case QUADS:
        AssertOrErrorF(vertex < 4, "Cannot access quad vertex number %u. A quad is only made of 4 vertices", vertex)
        break;
        
    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot access face vertex. Unimplemented geometry type.")
    }
}

Mesh::ConstVertex Mesh::ConstFace::GetVertex(uint8_t index) const
{
    AssertFaceReadable(index);
    if(m_MeshReference->GetMeshType() == TRIANGLE_FAN && index == 0)
        return ConstVertex(*m_MeshReference, 0);
    return ConstVertex(*m_MeshReference, m_FirstVertex + index);
}

Mesh::ConstVertex::iterator Mesh::ConstFace::begin() const
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")

    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")

    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case QUAD_STRIP:
    case TRIANGLES:
    case QUADS:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex);

    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }

    AssertOrError(false, "Cannot iterate on faces. Unimplemented geometry type.")
}

Mesh::ConstVertex::iterator Mesh::ConstFace::end() const
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")

    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")

    case TRIANGLES:
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex + 3);

    case QUADS:
    case QUAD_STRIP:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex + 4);

    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

Mesh::ConstVertex::iterator Mesh::ConstFace::last() const
{
    if (!IsValid()) return {};
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")

    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")

    case TRIANGLES:
    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex + 2);

    case QUADS:
    case QUAD_STRIP:
        return ConstVertex::iterator(*m_MeshReference, m_FirstVertex + 3);

    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

void Mesh::ConstFace::AssertFaceReadable(uint8_t vertex) const
{
    AssertOrError(IsValid(), "Tried to iterate or access a mesh from an invalid iterator")
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot access face vertex. This geometry type is not made of faces")

    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot access face vertex. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration")

    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case TRIANGLES:
        AssertOrErrorF(vertex < 3, "Cannot access triangle vertex number %u. A quad is only made of 4 vertices", vertex)
        break;

    case QUAD_STRIP:
    case QUADS:
        AssertOrErrorF(vertex < 4, "Cannot access quad vertex number %u. A quad is only made of 4 vertices", vertex)
        break;

    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot access face vertex. Unimplemented geometry type.")
    }
}

uint32_t Mesh::Faces::GetFaceFirstVertex(uint32_t index) const
{
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")

    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")

    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case QUAD_STRIP:
        return index;

    case TRIANGLES:
        return index * 3;

    case QUADS:
        return index * 4;

    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

uint32_t Mesh::ConstFaces::GetFaceFirstVertex(uint32_t index) const
{
    switch (m_MeshReference->GetMeshType())
    {
    case POINTS:
    case LINE_STRIP:
    case LINE_LOOP:
    case LINES:
    case LINE_STRIP_ADJACENCY:
    case LINES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. This geometry type is not made of faces.")

    case PATCHES:
    case TRIANGLE_STRIP_ADJACENCY:
    case TRIANGLES_ADJACENCY:
        ENUM_OUT_OF_RANGE("Cannot iterate on faces. PATCHES, TRIANGLE_STRIP_ADJACENCY and TRIANGLES_ADJACENCY geometry types is not supported for face iteration.")

    case TRIANGLE_STRIP:
    case TRIANGLE_FAN:
    case QUAD_STRIP:
        return index;

    case TRIANGLES:
        return index * 3;

    case QUADS:
        return index * 4;

    SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Cannot iterate on faces. Unimplemented geometry type.")
    }
}

void Mesh::CommitMesh()
{
    AssertOrWarnCall(bIsInEditMode, return, "Committed mesh that was not in edit mode.");
    AssertOrWarnCall(!m_positions.empty(), bIsInEditMode = false; return;, "Attempted to generate gpu mesh buffers of an empty mesh.");
    AssertOrError(m_normals.empty()             || m_positions.size() == m_normals.size(), "Impossible to commit mesh. Mesh vertex buffers missmatch.");
    AssertOrError(m_texture_coordinates.empty() || m_positions.size() == m_texture_coordinates.size(), "Impossible to commit mesh. Mesh vertex buffers missmatch.");
    
    GenerateTangents();
    
    bIsInEditMode = false;
    
    if(m_vertex_group.empty())
        m_vertex_group.push_back({{}, 0, {},  IsIndexedMesh() ? static_cast<unsigned int>(m_indexes.size()) : static_cast<unsigned int>(m_positions.size())});

    GenerateBounds();    
}

void Mesh::Clear(bool ResizeToZero)
{
    AssertOrWarnCall(!bIsInEditMode, return, "Attempted to edit a mesh that is already in edit mode.")
    
    if (ResizeToZero)
    {
        m_positions.resize(0);
        m_normals.resize(0);
        m_texture_coordinates.resize(0);
        m_indexes.resize(0);
        m_vertex_group.resize(0);
    }
    else
    {
        m_positions.clear();
        m_normals.clear();
        m_texture_coordinates.clear();
        m_indexes.clear();
        m_vertex_group.clear();
    }
}

void Mesh::GenerateBounds()
{
    for (auto & Group : m_vertex_group)
    {
        if(Group.VertexCount == 0)
        {
            Group.BoundsMin = Math::Point3f();
            Group.BoundsMax = Math::Point3f();
            continue;
        }
        
        Group.BoundsMin = ConstVertex(*this, Group.FirstVertex).Position();
        Group.BoundsMax = Group.BoundsMin;

        for(size_t i = Group.FirstVertex + 1, iend = Group.FirstVertex + Group.VertexCount; i < iend; i++)
        {
            ConstVertex v(*this, i);
            const Math::Point3f& p = v.Position();

            Group.BoundsMin.x = std::min(Group.BoundsMin.x, p.x);
            Group.BoundsMin.y = std::min(Group.BoundsMin.y, p.y);
            Group.BoundsMin.z = std::min(Group.BoundsMin.z, p.z);

            Group.BoundsMax.x = std::max(Group.BoundsMax.x, p.x);
            Group.BoundsMax.y = std::max(Group.BoundsMax.y, p.y);
            Group.BoundsMax.z = std::max(Group.BoundsMax.z, p.z);
        }
    }
}

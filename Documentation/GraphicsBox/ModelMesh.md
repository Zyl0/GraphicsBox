Mesh
====
[Home](../Documentation.md)

Header: ```<Modeling/Mesh.h>```

 - [What is a mesh](#what-is-a-mesh)
 - [Editing a mesh](#editing-a-mesh)
 - [Iterating through a mesh](#iterating-through-a-mesh)

## What is a mesh

The ```Mesh``` class is a CPU representation of a meshed explicit surface. It holds arrays of Vertices properties (Position, Normals, Tangents and Texture coordinates), an array of indices and a set of vertex groups, that describes a region of vertices with its bounds.

A mesh can contain (one at the time of) the following vertex types:
```c++
enum Mesh::VertexType : uint8_t
{
    POINTS = 0,
    LINE_STRIP,
    LINE_LOOP,
    LINES,
    LINE_STRIP_ADJACENCY,
    LINES_ADJACENCY,
    PATCHES,
    TRIANGLE_STRIP_ADJACENCY,
    TRIANGLES_ADJACENCY,
    TRIANGLE_STRIP,
    TRIANGLE_FAN,
    QUAD_STRIP,
    TRIANGLES,
    QUADS,
};
```
This vertex type corresponds to a OpenGL draw mode value (like GL_POINTS, GL_LINE_STRIP, GL_LINE_LOOP, etc).

A mesh vertex group is described as follows:
```c++
struct Mesh::VertexGroup
{
    // The index of the first vertex to draw.
    unsigned int FirstVertex;
    // The count of vertices to draw
    unsigned int VertexCount;
    
    // Bounds
    Math::Point3f BoundsMin;
    Math::Point3f BoundsMax;
};
```

Getting the mesh data can be done with the following operators:
```c++
class Mesh
{
public:
    // ...

    bool IsIndexedMesh() const;

    VertexType GetMeshType() const;

    std::span<const Math::Point3f> GetPositions() const;
    std::span<const Math::Vector3f> GetNormals() const;
    std::span<const Math::Vector3f> GetTangents() const;
    std::span<const Math::Vector2f> GetTextureCoordinates() const;
    std::span<const unsigned int>  GetIndices() const;
    std::span<const VertexGroup> GetVertexGroups() const;
    
    bool HasNormals() const;
    bool HasTangents() const;
    bool HasTextureCoordinates() const;

    uint32_t GetFaceCount() const;
    uint32_t GetVertexCount() const;

    // ...
};
```

## Editing a mesh

Getting the mesh data can be done with the following operators:
```c++
class Mesh
{
public:
    // ...

    // Initialize ore reset mesh vertex data (CPU Side) and put it in edit mode (allow mesh edition).
    void BeginMesh(VertexType meshType);

    // Put mesh in edit mode.
    void EditMesh();

    void AddVertexPosition(const Math::Point3f &p);
    void AddVertexNormal(const Math::Vector3f &n);
    void AddVertexTextureCoordinate(const Math::Vector2f &uv);
    void AddVertexPolygonIndex(unsigned int index);

    void AddVertexPositions(std::span<const Math::Point3f> ps);
    void AddVertexNormals(std::span<const Math::Vector3f> ns);
    void AddVertexTextureCoordinates(std::span<const Math::Vector2f> uvs);
    void AddVertexPolygonIndexes(std::span<const unsigned int> indexes);

    void SetVertexPosition(unsigned int i, const Math::Point3f &p);
    void SetVertexNormal(unsigned int i, const Math::Vector3f &n);
    void SetVertexTextureCoordinate(unsigned int i, const Math::Vector2f &uv);
    void SetVertexPolygonIndex(unsigned int i, unsigned int index);
    
    void AddVertexGroup(unsigned int first, unsigned int count);
    void SetVertexGroup(unsigned int i, unsigned int first, unsigned int count);

    void GenerateNormals();
    void GenerateTangents();
    void GenerateBounds();

    void Clear(bool ResizeToZero = false);
    void ClearTangents();

    void CommitMesh();
    // ...
};
```

Each modifications to the mesh requires the mesh to be in edit mode.

## Iterating through a mesh

The ```Mesh::Vertex``` and ```Mesh::ConstVertex``` are basic views over a given ```Mesh```'s vertex.
The ```Mesh::Vertex::iterator``` and ```Mesh::ConstVertex::iterator``` are iterators over these views. These views and iterators are a pointer to a mesh and a vertex index. These views handles automatically if the mesh uses an index buffer. So an indexed mesh and a ```Mesh::Vertex``` targeting the 5th vertex, would target the vertex at the 5th index of the index buffer.
From these views you can access/edit a vertex Position/Normal/Tangent/TextureCoordinate. For safety reasons, ```Mesh::Vertex``` and ```Mesh::Vertex::iterator``` can only be created if the mesh is in edit mode. If not use ```Mesh::ConstVertex``` and ```Mesh::ConstVertex::iterator``` instead.
```c++
class Mesh
{
public:
    // ...

    struct Vertex/ConstVertex
    {
        using iterator =  /*...*/;
        using const_iterator = /*...*/;
        
        Math::Point3f& Position(); // Available only in the Mesh::Vertex view
        const Math::Point3f& Position() const;

        Math::Vector3f& Normal(); // Available only in the Mesh::Vertex view
        const Math::Vector3f& Normal() const;

        Math::Vector3f& Tangent(); // Available only in the Mesh::Vertex view
        const Math::Vector3f& Tangent() const;

        Math::Vector2f& TextureCoordinate(); // Available only in the Mesh::Vertex view
        const Math::Vector2f& TextureCoordinate() const;

        bool IsValid() const;m_MeshReference->GetVertexCount();
        Mesh* GetMesh(); // Available only in the Mesh::Vertex view
        const Mesh* GetMesh() const;
        uint32_t GetIndex() const;
    };

    // ...
};
```

The ```Mesh::Face``` and ```Mesh::ConstFace``` are views over a given ```Mesh```'s face. This requires the ```Mesh::VertexType``` to be set to either ```TRIANGLE_STRIP```, ```TRIANGLE_FAN```, ```QUAD_STRIP```, ```TRIANGLES```, or ```QUADS``` (```TRIANGLE_STRIP_ADJACENCY``` and ```TRIANGLES_ADJACENCY``` are not supported yet) to represent valid faces.
From a ```Mesh::Face``` and ```Mesh::ConstFace``` it is possible to iterate over its ```Mesh::Vertex``` and ```Mesh::ConstVertex``` through the ```Mesh::Face::begin()```, ```Mesh::ConstFace::begin()```, ```Mesh::Face::end()``` and ```Mesh::ConstFace::end()``` functions.
The ```Mesh::Face::iterator``` and ```Mesh::ConstFace::iterator``` are iterators over these views (```Mesh::Face``` and ```Mesh::ConstFace```). These views and iterators are a pointer to a mesh and a base vertex index. These views handles the ```Mesh::VertexType``` when iterating or accessing a face or vertex.
From these views you can access/edit a vertex Position/Normal/Tangent/TextureCoordinate from each vertices of the face. For safety reasons, ```Mesh::Face``` and ```Mesh::Face::iterator``` can only be created if the mesh is in edit mode. If not use ```Mesh::ConstFace``` and ```Mesh::ConstFace::iterator``` instead.
```c++
class Mesh
{
public:
    // ...

    struct Face/ConstFace
    {
        using iterator = FaceIterator;
        using const_iterator = ConstFaceIterator;

        Vertex GetVertex(uint8_t index); // Available only in the Mesh::Face view
        ConstVertex GetVertex(uint8_t index) const;
        Vertex operator[] (uint8_t index); // Available only in the Mesh::Face view
        ConstVertex operator[] (uint8_t index) const;

        Math::Point3f& Position(uint8_t vertex); // Available only in the Mesh::Face view
        const Math::Point3f& Position(uint8_t vertex) const;

        Math::Vector3f& Normal(uint8_t vertex); // Available only in the Mesh::Face view
        const Math::Vector3f& Normal(uint8_t vertex) const;

        Math::Vector3f& Tangent(uint8_t vertex); // Available only in the Mesh::Face view
        const Math::Vector3f& Tangent(uint8_t vertex) const;

        Math::Vector2f& TextureCoordinate(uint8_t vertex); // Available only in the Mesh::Face view
        const Math::Vector2f& TextureCoordinate(uint8_t vertex) const;

        Vertex::iterator begin(); // Available only in the Mesh::Face view
        ConstVertex::iterator begin() const;
        Vertex::iterator end(); // Available only in the Mesh::Face view
        ConstVertex::iterator end() const;
     
        Vertex::iterator first(); // Available only in the Mesh::Face view
        ConstVertex::iterator first() const;
        Vertex::iterator last(); // Available only in the Mesh::Face view
        ConstVertex::iterator last() const;

        bool IsValid() const;
        Mesh* GetMesh(); // Available only in the Mesh::Face view
        const Mesh* GetMesh() const;
        uint32_t FirstVertex() const;
    };

    // ...
};
```

The ```Mesh::Faces``` and ```Mesh::ConstFaces``` are basic views over a given ```Mesh```'s faces. It allows iteration over them handling ```Mesh::VertexType``` during iteration. It uses the ```Mesh::Face::iterator``` and ```Mesh::ConstFace::iterator``` iterators, requiring the ```Mesh::VertexType``` to be set to either ```TRIANGLE_STRIP```, ```TRIANGLE_FAN```, ```QUAD_STRIP```, ```TRIANGLES```, or ```QUADS``` (```TRIANGLE_STRIP_ADJACENCY``` and ```TRIANGLES_ADJACENCY``` are not supported yet) to represent valid faces.
```c++
class Mesh
{
public:
    // ...

    struct Faces/ConstFaces
    {
        using iterator = FaceIterator;
        using const_iterator = ConstFaceIterator;

        Vertex operator[] (uint8_t index); // Available only in the Mesh::Face view
        ConstVertex operator[] (uint8_t index) const;

        Vertex::iterator begin(); // Available only in the Mesh::Face view
        ConstVertex::iterator begin() const;
        Vertex::iterator end(); // Available only in the Mesh::Face view
        ConstVertex::iterator end() const;
     
        Vertex::iterator first(); // Available only in the Mesh::Face view
        ConstVertex::iterator first() const;
        Vertex::iterator last(); // Available only in the Mesh::Face view
        ConstVertex::iterator last() const;

        bool IsValid() const;
        Mesh* GetMesh(); // Available only in the Mesh::Face view
        const Mesh* GetMesh() const;
        uint32_t FirstVertex() const;
    };

    // ...
};
```
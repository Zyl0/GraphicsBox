#include "Modules/FrameGraph/Helpers/DrawCommands.h"

#include "Modules/Rendering/Tools/FrustumCulling.h"
#include "Rendering/Compute.h"
#include "Rendering/Debug.h"
#include "Rendering/Uniforms.h"

namespace FrameGraph
{
    void DrawGLTFScene(const CommandContext& Resources, const Pipeline& Pipeline, const DrawGLTFSettings& Settings, std::span<const uint32_t> InstanceList)
    {
        size_t PreviousMesh = std::numeric_limits<size_t>::max(), PreviousMaterial = std::numeric_limits<size_t>::max();
        
        // Scene storage buffers
        if (Settings.CurrentCameraBufferBinding >= 0) SetUniform(Settings.CurrentCameraBufferBinding, Resources.GetCameraBuffer());
        if (Settings.PreviousCameraBufferBinding >= 0 && Resources.GetPreviousCamerasBuffer())
        {
            SetUniform(Settings.PreviousCameraBufferBinding, *Resources.GetPreviousCamerasBuffer());
        }
        
        GLint GLTFBaseColor, GLTFRoughness, GLTFMetalness, GLTFEmissiveColor, GLTFSpecularColor, GLTFMaterialFlags;
        GLint  GLTFUseColorTexture, GLTFUseNormalTexture, GLTFUseMRTexture, GLTFUseAOTexture, GLTFUseSpecularTexture, GLTFUseEmissiveTexture;
        GLint GLTFTexColor, GLTFTexNormal, GLTFTexMR, GLTFTexAO, GLTFTexSpecular, GLTFTexEmissive;
        if (Settings.BindMaterial)
        {
            if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsBuffers)
            {
            }
            else if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsUnifiedBuffer)
            {
            }
            else
            {
                GLTFBaseColor = GetUniformLocation(Pipeline, "BaseColor");
                GLTFEmissiveColor = GetUniformLocation(Pipeline, "EmissiveColor");
                GLTFSpecularColor = GetUniformLocation(Pipeline, "SpecularColor");
                GLTFRoughness = GetUniformLocation(Pipeline, "Roughness");
                GLTFMetalness = GetUniformLocation(Pipeline, "Metalness");
                GLTFMaterialFlags = GetUniformLocation(Pipeline, "MaterialFlags");
            
                GLTFUseColorTexture = GetUniformLocation(Pipeline, "UseColorTexture");
                GLTFUseNormalTexture = GetUniformLocation(Pipeline, "UseNormalTexture");
                GLTFUseMRTexture = GetUniformLocation(Pipeline, "UseMRTexture");
                GLTFUseAOTexture = GetUniformLocation(Pipeline, "UseAOTexture");
                GLTFUseSpecularTexture = GetUniformLocation(Pipeline, "UseSpecularTexture");
                GLTFUseEmissiveTexture = GetUniformLocation(Pipeline, "UseEmissiveTexture");
            }
            GLTFTexColor = GetUniformLocation(Pipeline, "texColor");
            GLTFTexNormal = GetUniformLocation(Pipeline, "texNormal");
            GLTFTexMR = GetUniformLocation(Pipeline, "texMR");
            GLTFTexAO = GetUniformLocation(Pipeline, "texAO");
            GLTFTexSpecular = GetUniformLocation(Pipeline, "texSpecular");
            GLTFTexEmissive = GetUniformLocation(Pipeline, "texEmissive");
        }
        
        GLint GLTFModelMatrix = GetUniformLocation(Pipeline, "Model");
        
        bool UseDrawCallList = !InstanceList.empty();
        for (size_t i = 0, iend = UseDrawCallList ? InstanceList.size() : Resources.Scene().instances.size(); i < iend; i++)
        {
            if (UseDrawCallList)
            {
                if (InstanceList[i] == std::numeric_limits<uint32_t>::max()) break;
            }
            
            size_t instIndex = UseDrawCallList ? InstanceList[i] : i;
            const Scene::MeshInstance& Instance = Resources.Scene().instances[instIndex];
            
            const MeshObject& Mesh = Resources.Scene().meshes[Instance.mesh];
            const Mesh::VertexGroup& Group = Mesh.GetGroups()[Instance.vertexGroup];
            const Scene::Transform& Transform = Resources.Scene().transforms[Instance.transform];
            const GLTF::Material& Material = Resources.Scene().materials[Instance.material];
            const UniformBuffer* MaterialBuffer = Resources.Scene().Extension & Scene::GPUScene::MaterialsAsBuffers ?
                &Resources.Scene().materialUniformBuffers[Instance.material] :
                nullptr;
            
            // Filter by material
            if ((Settings.Filters.MaterialFlagsExclude & Material.flags) != GLTF::Material::None) continue; 
            if ((Settings.Filters.MaterialFlagsRequire & Material.flags) != Settings.Filters.MaterialFlagsRequire) continue;
            
            switch (Transform.Type)
            {
            case Scene::Transform::Properties:
                {
                    Math::Transform4f TransformMatrix = Transform.Value.asProperties.GetTransform();
                
                    if (Settings.Filters.FrustumCulling && !Rendering::frustumCullingTest(Resources.GetCamera(Settings.Camera).Camera_WorldToProj(), TransformMatrix, Group.BoundsMin, Group.BoundsMax)) continue;
                
                    SetUniform(GLTFModelMatrix, TransformMatrix);
                }
            break;
                    
            case Scene::Transform::Matrix:
                {
                    if (Settings.Filters.FrustumCulling && !Rendering::frustumCullingTest(Resources.GetCamera(Settings.Camera).Camera_WorldToProj(), Transform.Value.asMatrix, Group.BoundsMin, Group.BoundsMax)) continue;
                
                    SetUniform(GLTFModelMatrix, Transform.Value.asMatrix);
                }
            break;
                    
            SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported transform type")
            }
            
            if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
            {
                if (PreviousMaterial != std::numeric_limits<size_t>::max() && PreviousMaterial != Instance.material) PopDebugMarker(); // Mesh
                if (Settings.BindMaterial && PreviousMesh != std::numeric_limits<size_t>::max() && PreviousMesh != Instance.mesh) PopDebugMarker(); // Material
            }
            
            // Material
            if (Settings.BindMaterial)
            {
                if (PreviousMaterial == std::numeric_limits<size_t>::max() || PreviousMaterial != Instance.material)
                {
                    if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
                    {
                        PushDebugMarker(Resources.Scene().materialNames[Instance.material]);
                    }
                    
                    if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsBuffers)
                    {
                        SetUniform(Settings.GLTFMaterialBufferBinding, *MaterialBuffer);
                    }
                    else if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsUnifiedBuffer)
                    {
                        AssertOrError(false, "Feature not yet supported")
                    }
                    else
                    {
                        SetUniform(GLTFBaseColor, Material.color);
                        SetUniform(GLTFSpecularColor, Material.specularColor.xyz());
                        SetUniform(GLTFEmissiveColor, Material.emissive.xyz());
                        SetUniform(GLTFRoughness, Material.roughness);
                        SetUniform(GLTFMetalness, Material.metallic);
                        SetUniform(GLTFMaterialFlags, (uint32_t)Material.flags);
                    
                        SetUniform(GLTFUseColorTexture, Material.colorTexture != UINT64_MAX);
                        SetUniform(GLTFUseNormalTexture, Material.normalTexture != UINT64_MAX);
                        SetUniform(GLTFUseMRTexture, Material.metallicRoughnessTexture != UINT64_MAX);
                        SetUniform(GLTFUseAOTexture, Material.occlusionTexture != UINT64_MAX);
                        SetUniform(GLTFUseSpecularTexture, Material.specularTexture != UINT64_MAX);
                        SetUniform(GLTFUseEmissiveTexture, Material.emissiveTexture != UINT64_MAX);
                    }
                
                    if (Settings.MaterialSampler)
                    {
                        if (Material.colorTexture != UINT64_MAX)                SetUniform(GLTFTexColor, Settings.TextureUnitOffset + 0, Resources.Scene().textures[Material.colorTexture], *Settings.MaterialSampler);
                        if (Material.normalTexture != UINT64_MAX)               SetUniform(GLTFTexNormal, Settings.TextureUnitOffset + 1, Resources.Scene().textures[Material.normalTexture], *Settings.MaterialSampler);
                        if (Material.metallicRoughnessTexture != UINT64_MAX)    SetUniform(GLTFTexMR, Settings.TextureUnitOffset + 2, Resources.Scene().textures[Material.metallicRoughnessTexture], *Settings.MaterialSampler);
                        if (Material.occlusionTexture != UINT64_MAX)            SetUniform(GLTFTexAO, Settings.TextureUnitOffset + 3, Resources.Scene().textures[Material.occlusionTexture], *Settings.MaterialSampler);
                        if (Material.specularTexture != UINT64_MAX)             SetUniform(GLTFTexSpecular, Settings.TextureUnitOffset + 4, Resources.Scene().textures[Material.specularTexture], *Settings.MaterialSampler);
                        if (Material.emissiveTexture != UINT64_MAX)             SetUniform(GLTFTexEmissive, Settings.TextureUnitOffset + 5, Resources.Scene().textures[Material.emissiveTexture], *Settings.MaterialSampler);
                    }
                    else
                    {
                        if (Material.colorTexture != UINT64_MAX)                SetUniform(GLTFTexColor, Settings.TextureUnitOffset + 0, Resources.Scene().textures[Material.colorTexture]);
                        if (Material.normalTexture != UINT64_MAX)               SetUniform(GLTFTexNormal, Settings.TextureUnitOffset + 1, Resources.Scene().textures[Material.normalTexture]);
                        if (Material.metallicRoughnessTexture != UINT64_MAX)    SetUniform(GLTFTexMR, Settings.TextureUnitOffset + 2, Resources.Scene().textures[Material.metallicRoughnessTexture]);
                        if (Material.occlusionTexture != UINT64_MAX)            SetUniform(GLTFTexAO, Settings.TextureUnitOffset + 3, Resources.Scene().textures[Material.occlusionTexture]);
                        if (Material.specularTexture != UINT64_MAX)             SetUniform(GLTFTexSpecular, Settings.TextureUnitOffset + 4, Resources.Scene().textures[Material.specularTexture]);
                        if (Material.emissiveTexture != UINT64_MAX)             SetUniform(GLTFTexEmissive, Settings.TextureUnitOffset + 5, Resources.Scene().textures[Material.emissiveTexture]);
                    }
                }
            }
            
            if (PreviousMesh == std::numeric_limits<size_t>::max() || PreviousMesh != Instance.mesh)
            {
                if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
                {
                    PushDebugMarker(Resources.Scene().meshNames[Instance.mesh]);
                }
                
                Bind(Mesh.GetVAO());
                
                if (Mesh.GetIndexBuffer().has_value())
                {
                    const IndexBuffer& indexBuffer = Mesh.GetIndexBuffer().value();
                    Bind(indexBuffer);
                }
            }
            if (Mesh.GetIndexBuffer().has_value())
            {
                const IndexBuffer& indexBuffer = Mesh.GetIndexBuffer().value();
            
                glDrawElements(ToGLGeometryType(Mesh.GetVertexType()), Group.VertexCount, ToGLIndexType(indexBuffer.GetIndexType()), (void*)(Group.FirstVertex * ToGLIndexSize(indexBuffer.GetIndexType())));
            }
            else
            {
                glDrawArrays(ToGLGeometryType(Mesh.GetVertexType()), Group.FirstVertex, Group.VertexCount);
            }
            
            PreviousMesh = Instance.mesh;
            PreviousMaterial = Instance.material;
            
            if (i + 1 >= iend)
            {
                UnBind(Mesh.GetVAO());
                GLCall(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0)) // TODO introduce resource unbind from type and not object
                
                if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
                {
                    PopDebugMarker(); // Mesh
                    if (Settings.BindMaterial) PopDebugMarker(); // Material
                }
            }
        }
    }

    size_t DrawGLTFElementListSize(const CommandContext& Resources, FrameGraph::Location Camera, const DrawGLTFFilters& Filters)
    {
        size_t count = 0;
        for (size_t i = 0, iend = Resources.Scene().instances.size(); i < iend; i++)
        {
            const Scene::MeshInstance& Instance = Resources.Scene().instances[i];
            
            const MeshObject& Mesh = Resources.Scene().meshes[Instance.mesh];
            const Mesh::VertexGroup& Group = Mesh.GetGroups()[Instance.vertexGroup];
            const Scene::Transform& Transform = Resources.Scene().transforms[Instance.transform];
            const GLTF::Material& Material = Resources.Scene().materials[Instance.material];
            
            // Filter by material
            if ((Filters.MaterialFlagsExclude & Material.flags) != GLTF::Material::None) continue; 
            if ((Filters.MaterialFlagsRequire & Material.flags) != Filters.MaterialFlagsRequire) continue;
            
            switch (Transform.Type)
            {
            case Scene::Transform::Properties:
                {
                    Math::Transform4f TransformMatrix = Transform.Value.asProperties.GetTransform();
                
                    if (Filters.FrustumCulling && !Rendering::frustumCullingTest(Resources.GetCamera(Camera).Camera_WorldToProj(), TransformMatrix, Group.BoundsMin, Group.BoundsMax)) continue;
                }
            break;
                    
            case Scene::Transform::Matrix:
                {
                    if (Filters.FrustumCulling && !Rendering::frustumCullingTest(Resources.GetCamera(Camera).Camera_WorldToProj(), Transform.Value.asMatrix, Group.BoundsMin, Group.BoundsMax)) continue;
                }
            break;
                    
            SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported transform type")
            }
            
            count++;
        }
        
        return count;
    }

    void DrawGLTFElementListCollect(const CommandContext& Resources, FrameGraph::Location Camera, std::span<uint32_t> ElementList, const DrawGLTFFilters& Filters)
    {
        size_t CurrentElement = 0;
        for (size_t i = 0, iend = Resources.Scene().instances.size(); i < iend; i++)
        {
            const Scene::MeshInstance& Instance = Resources.Scene().instances[i];
            
            const MeshObject& Mesh = Resources.Scene().meshes[Instance.mesh];
            const Mesh::VertexGroup& Group = Mesh.GetGroups()[Instance.vertexGroup];
            const Scene::Transform& Transform = Resources.Scene().transforms[Instance.transform];
            const GLTF::Material& Material = Resources.Scene().materials[Instance.material];
            
            // Filter by material
            if ((Filters.MaterialFlagsExclude & Material.flags) != GLTF::Material::None) continue; 
            if ((Filters.MaterialFlagsRequire & Material.flags) != Filters.MaterialFlagsRequire) continue;
            
            // Culling
            if (Filters.FrustumCulling)
            {
                switch (Transform.Type)
                {
                case Scene::Transform::Properties:
                    {
                        Math::Transform4f TransformMatrix = Transform.Value.asProperties.GetTransform();
                
                        if (!Rendering::frustumCullingTest(Resources.GetCamera(Camera).Camera_WorldToProj(), TransformMatrix, Group.BoundsMin, Group.BoundsMax)) continue;
                    }
                break;
                    
                case Scene::Transform::Matrix:
                    {
                        if (!Rendering::frustumCullingTest(Resources.GetCamera(Camera).Camera_WorldToProj(), Transform.Value.asMatrix, Group.BoundsMin, Group.BoundsMax)) continue;
                    }
                break;
                    
                SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported transform type")
                }
            }

            
            ElementList[CurrentElement++] = i;
        }
        
        // Mark the end of the drawcall list if bigger than required
        if (CurrentElement < ElementList.size()) ElementList[CurrentElement] = std::numeric_limits<uint32_t>::max();
    }

    void DrawGLTFElementListSort(const CommandContext& Resources, FrameGraph::Location Camera, std::span<uint32_t> ElementList, DrawGLTFSortingProfile SortProfile)
    {
        size_t ElementCount = 0;
        for (ElementCount = 0; ElementCount < ElementList.size(); ElementCount++)
        {
            if (ElementList[ElementCount] == std::numeric_limits<uint32_t>::max()) break;
        }
        
        switch (SortProfile)
        {
        case SP_SortForRenderingShadedElements:
            std::sort(ElementList.begin(), ElementList.begin() + ElementCount, [&Resources](uint32_t a, uint32_t b) -> bool
            {
                // return true if is less so false is greater or equal
                
                const Scene::MeshInstance& InstanceA = Resources.Scene().instances[a];
                // const MeshObject& MeshA = Resources.Scene().meshes[InstanceA.mesh];
                // const Mesh::VertexGroup& GroupA = MeshA.GetGroups()[InstanceA.vertexGroup];
                // const Scene::Transform& TransformA = Resources.Scene().transforms[InstanceA.transform];
                // const GLTF::Material& MaterialA = Resources.Scene().materials[InstanceA.material];
                
                const Scene::MeshInstance& InstanceB = Resources.Scene().instances[b];
                // const MeshObject& MeshB = Resources.Scene().meshes[InstanceB.mesh];
                // const Mesh::VertexGroup& GroupB = MeshB.GetGroups()[InstanceB.vertexGroup];
                // const Scene::Transform& TransformB = Resources.Scene().transforms[InstanceB.transform];
                // const GLTF::Material& MaterialB = Resources.Scene().materials[InstanceB.material];
                
                if (InstanceA.material != InstanceB.material)
                {
                    return InstanceA.material < InstanceB.material;
                }
                
                return InstanceA.mesh < InstanceB.mesh;
            });
            break;
            
        case SP_SortForRenderingDepthBuffer:
            std::sort(ElementList.begin(), ElementList.begin() + ElementCount, [&Resources, Camera](uint32_t a, uint32_t b) -> bool
            {
                // return true if is less so false is greater or equal
                         
                const Scene::MeshInstance& InstanceA = Resources.Scene().instances[a];
                const MeshObject& MeshA = Resources.Scene().meshes[InstanceA.mesh];
                const Mesh::VertexGroup& GroupA = MeshA.GetGroups()[InstanceA.vertexGroup];
                const Scene::Transform& TransformA = Resources.Scene().transforms[InstanceA.transform];
                // const GLTF::Material& MaterialA = Resources.Scene().materials[InstanceA.material];
                         
                const Scene::MeshInstance& InstanceB = Resources.Scene().instances[b];
                const MeshObject& MeshB = Resources.Scene().meshes[InstanceB.mesh];
                const Mesh::VertexGroup& GroupB = MeshB.GetGroups()[InstanceB.vertexGroup];
                const Scene::Transform& TransformB = Resources.Scene().transforms[InstanceB.transform];
                // const GLTF::Material& MaterialB = Resources.Scene().materials[InstanceB.material];
             
                Math::Vector4f CenterA = Math::Vector4f(GroupA.BoundsMax - GroupA.BoundsMin, 1.f);
                switch (TransformA.Type)
                {
                case Scene::Transform::Properties:
                    {
                        CenterA = Resources.GetCamera(Camera).Camera_WorldToProj.matrix * (TransformA.Value.asProperties.GetTransform() * CenterA);
                    }
                break;
                                 
                case Scene::Transform::Matrix:
                    {
                        CenterA = Resources.GetCamera(Camera).Camera_WorldToProj.matrix * (TransformA.Value.asMatrix * CenterA);
                    }
                break;
                                 
                SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported transform type")
                }
                CenterA.xyz() = CenterA.xyz() / CenterA.w;
                 
                Math::Vector4f CenterB = Math::Vector4f(GroupB.BoundsMax - GroupB.BoundsMin, 1.f);
                switch (TransformA.Type)
                {
                case Scene::Transform::Properties:
                    {
                        CenterB = Resources.GetCamera(Camera).Camera_WorldToProj.matrix * (TransformB.Value.asProperties.GetTransform() * CenterB);
                    }
                break;
                                 
                case Scene::Transform::Matrix:
                    {
                        CenterB = Resources.GetCamera(Camera).Camera_WorldToProj.matrix * (TransformB.Value.asMatrix * CenterB);
                    }
                break;
                                 
                SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported transform type")
                }
                CenterB.xyz() = CenterB.xyz() / CenterB.w;
             
                return CenterA.z < CenterB.z;
            });
            break;

        case _SP_SortForMultiDrawElements:
            std::sort(ElementList.begin(), ElementList.begin() + ElementCount, [&Resources](uint32_t a, uint32_t b) -> bool
            {
                // return true if is less so false is greater or equal
                            
                const Scene::MeshInstance& InstanceA = Resources.Scene().instances[a];
                // const MeshObject& MeshA = Resources.Scene().meshes[InstanceA.mesh];
                // const Mesh::VertexGroup& GroupA = MeshA.GetGroups()[InstanceA.vertexGroup];
                // const Scene::Transform& TransformA = Resources.Scene().transforms[InstanceA.transform];
                // const GLTF::Material& MaterialA = Resources.Scene().materials[InstanceA.material];
                            
                const Scene::MeshInstance& InstanceB = Resources.Scene().instances[b];
                // const MeshObject& MeshB = Resources.Scene().meshes[InstanceB.mesh];
                // const Mesh::VertexGroup& GroupB = MeshB.GetGroups()[InstanceB.vertexGroup];
                // const Scene::Transform& TransformB = Resources.Scene().transforms[InstanceB.transform];
                // const GLTF::Material& MaterialB = Resources.Scene().materials[InstanceB.material];
                            
                if (InstanceA.mesh != InstanceB.mesh)
                {
                    return InstanceA.mesh < InstanceB.mesh;
                }
                
                if (InstanceA.material < InstanceB.material)
                {
                    return InstanceA.material < InstanceB.material;
                }
                            
                return InstanceA.vertexGroup < InstanceB.vertexGroup;
            });
            break;
            
        SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported draw call list sorting profile")
        }
    }

    void MultiDrawGLTFScene(const CommandContext& Resources, const Pipeline& DrawPipeline, const Pipeline& PreparePipeline, const MultiDrawGLTFSettings& Settings)
    {
        const MultiDrawContextData* MultiDraw = Resources.GetContextDataAs<MultiDrawContextData>(Settings.MultiDrawContextData); 
        AssertOrError(MultiDraw, "MultiDrawContextData is invalid")
        
        size_t PreviousMesh = std::numeric_limits<size_t>::max(), PreviousMaterial = std::numeric_limits<size_t>::max();
        
        // Scene storage buffers
        if (Settings.DrawCurrentCameraBufferBinding >= 0) SetUniform(Settings.DrawCurrentCameraBufferBinding, Resources.GetCameraBuffer());
        if (Settings.DrawPreviousCameraBufferBinding >= 0 && Resources.GetPreviousCamerasBuffer())
        {
            SetUniform(Settings.DrawPreviousCameraBufferBinding, *Resources.GetPreviousCamerasBuffer());
        }
        
        GLint GLTFBaseColor, GLTFRoughness, GLTFMetalness, GLTFEmissiveColor, GLTFSpecularColor, GLTFMaterialFlags;
        GLint  GLTFUseColorTexture, GLTFUseNormalTexture, GLTFUseMRTexture, GLTFUseAOTexture, GLTFUseSpecularTexture, GLTFUseEmissiveTexture;
        GLint GLTFTexColor, GLTFTexNormal, GLTFTexMR, GLTFTexAO, GLTFTexSpecular, GLTFTexEmissive;
        if (Settings.BindMaterial)
        {
            if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsBuffers)
            {
            }
            else if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsUnifiedBuffer)
            {
            }
            else
            {
                GLTFBaseColor = GetUniformLocation(DrawPipeline, "BaseColor");
                GLTFEmissiveColor = GetUniformLocation(DrawPipeline, "EmissiveColor");
                GLTFSpecularColor = GetUniformLocation(DrawPipeline, "SpecularColor");
                GLTFRoughness = GetUniformLocation(DrawPipeline, "Roughness");
                GLTFMetalness = GetUniformLocation(DrawPipeline, "Metalness");
                GLTFMaterialFlags = GetUniformLocation(DrawPipeline, "MaterialFlags");
            
                GLTFUseColorTexture = GetUniformLocation(DrawPipeline, "UseColorTexture");
                GLTFUseNormalTexture = GetUniformLocation(DrawPipeline, "UseNormalTexture");
                GLTFUseMRTexture = GetUniformLocation(DrawPipeline, "UseMRTexture");
                GLTFUseAOTexture = GetUniformLocation(DrawPipeline, "UseAOTexture");
                GLTFUseSpecularTexture = GetUniformLocation(DrawPipeline, "UseSpecularTexture");
                GLTFUseEmissiveTexture = GetUniformLocation(DrawPipeline, "UseEmissiveTexture");
            }
            GLTFTexColor = GetUniformLocation(DrawPipeline, "texColor");
            GLTFTexNormal = GetUniformLocation(DrawPipeline, "texNormal");
            GLTFTexMR = GetUniformLocation(DrawPipeline, "texMR");
            GLTFTexAO = GetUniformLocation(DrawPipeline, "texAO");
            GLTFTexSpecular = GetUniformLocation(DrawPipeline, "texSpecular");
            GLTFTexEmissive = GetUniformLocation(DrawPipeline, "texEmissive");
        }
        
        GLint GLTFModelMatrix = GetUniformLocation(DrawPipeline, "Model");
        GLint MultiDrawCameraIndex = GetUniformLocation(PreparePipeline, "CameraIndex");
        GLint MultiDrawGroupOffset = GetUniformLocation(PreparePipeline, "GroupOffset");
        GLint MultiDrawGroupSize = GetUniformLocation(PreparePipeline, "GroupSize");
        
        for (size_t i = 0; i < MultiDraw->Groups.size(); ++i)
        {
            const auto & group = MultiDraw->Groups[i];
            
            const MeshObject& Mesh = Resources.Scene().meshes[group.Mesh];
            const Mesh::VertexGroup& Group = Mesh.GetGroups()[group.VertexGroup];
            const GLTF::Material& Material = Resources.Scene().materials[group.Material];
            const UniformBuffer* MaterialBuffer = Resources.Scene().Extension & Scene::GPUScene::MaterialsAsBuffers ?
                &Resources.Scene().materialUniformBuffers[group.Material] :
                nullptr;
            
            // Filter by material
            if ((Settings.Filters.MaterialFlagsExclude & Material.flags) != GLTF::Material::None) continue; 
            if ((Settings.Filters.MaterialFlagsRequire & Material.flags) != Settings.Filters.MaterialFlagsRequire) continue;
            
            if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
            {
                if (PreviousMaterial != std::numeric_limits<size_t>::max() && PreviousMaterial != group.Material) PopDebugMarker(); // Mesh
                if (Settings.BindMaterial && PreviousMesh != std::numeric_limits<size_t>::max() && PreviousMesh != group.Mesh) PopDebugMarker(); // Material
            }
            
            // Clear Previous Commands
            const GLuint zero = 0;
            glBindBuffer(GL_DRAW_INDIRECT_BUFFER, Resources.Get<StorageBuffer>(Mesh.GetIndexBuffer().has_value() ? MultiDraw->DrawElementsCommandBuffer : MultiDraw->DrawArraysCommandBuffer).Handle());
            glClearBufferSubData(GL_DRAW_INDIRECT_BUFFER, GL_R32UI, 4, sizeof(GLuint), GL_RED_INTEGER, GL_UNSIGNED_INT, &zero); // clears instanceCount field
            
            // Draw Indirect prepass
            Bind(PreparePipeline);
            if (Settings.PrepareCurrentCameraBufferBinding >= 0)        SetUniform(Settings.PrepareCurrentCameraBufferBinding, Resources.GetCameraBuffer());
            if (Settings.PrepareIndirectDrawCommandBufferBinding >= 0)  SetUniform(Settings.PrepareIndirectDrawCommandBufferBinding, Resources.Get<StorageBuffer>(Mesh.GetIndexBuffer().has_value() ? MultiDraw->DrawElementsCommandBuffer : MultiDraw->DrawArraysCommandBuffer));
            if (Settings.PrepareInstanceTransformsBufferBinding >= 0)   SetUniform(Settings.PrepareInstanceTransformsBufferBinding, Resources.Get<StorageBuffer>(MultiDraw->TransformsBuffer));
            if (Settings.PrepareInstanceVertexGroupsBufferBinding >= 0) SetUniform(Settings.PrepareInstanceVertexGroupsBufferBinding, Resources.Get<StorageBuffer>(MultiDraw->VertexGroupsBuffer));
            if (Settings.PrepareInstancesBufferBinding >= 0)            SetUniform(Settings.PrepareInstancesBufferBinding, Resources.Get<StorageBuffer>(MultiDraw->InstancesBuffer));
            if (Settings.PrepareMultiDrawParamBufferBinding >= 0)       SetUniform(Settings.PrepareMultiDrawParamBufferBinding, Resources.Get<StorageBuffer>(MultiDraw->MultiDrawParamBuffer));
            SetUniform(MultiDrawCameraIndex, (uint32_t)Settings.Camera);
            SetUniform(MultiDrawGroupOffset, group.GroupOffset);
            SetUniform(MultiDrawGroupSize, group.GroupCount);
            ComputeDispatch(PreparePipeline, CalcBlockCount(group.GroupCount, 256));
            
            ComputeBarrier(BT_Command | BT_ShaderStorage);
            
            Bind(DrawPipeline);
            
            // Material
            if (Settings.BindMaterial)
            {
                if (PreviousMaterial == std::numeric_limits<size_t>::max() || PreviousMaterial != group.Material)
                {
                    if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
                    {
                        PushDebugMarker(Resources.Scene().materialNames[group.Material]);
                    }
                    
                    if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsBuffers)
                    {
                        SetUniform(Settings.DrawGLTFMaterialBufferBinding, *MaterialBuffer);
                    }
                    else if (Resources.Scene().Extension & Scene::GPUScene::MaterialsAsUnifiedBuffer)
                    {
                        AssertOrError(false, "Feature not yet supported")
                    }
                    else
                    {
                        SetUniform(GLTFBaseColor, Material.color);
                        SetUniform(GLTFSpecularColor, Material.specularColor.xyz());
                        SetUniform(GLTFEmissiveColor, Material.emissive.xyz());
                        SetUniform(GLTFRoughness, Material.roughness);
                        SetUniform(GLTFMetalness, Material.metallic);
                        SetUniform(GLTFMaterialFlags, (uint32_t)Material.flags);
                    
                        SetUniform(GLTFUseColorTexture, Material.colorTexture != UINT64_MAX);
                        SetUniform(GLTFUseNormalTexture, Material.normalTexture != UINT64_MAX);
                        SetUniform(GLTFUseMRTexture, Material.metallicRoughnessTexture != UINT64_MAX);
                        SetUniform(GLTFUseAOTexture, Material.occlusionTexture != UINT64_MAX);
                        SetUniform(GLTFUseSpecularTexture, Material.specularTexture != UINT64_MAX);
                        SetUniform(GLTFUseEmissiveTexture, Material.emissiveTexture != UINT64_MAX);
                    }
                
                    if (Settings.MaterialSampler)
                    {
                        if (Material.colorTexture != UINT64_MAX)                SetUniform(GLTFTexColor, Settings.TextureUnitOffset + 0, Resources.Scene().textures[Material.colorTexture], *Settings.MaterialSampler);
                        if (Material.normalTexture != UINT64_MAX)               SetUniform(GLTFTexNormal, Settings.TextureUnitOffset + 1, Resources.Scene().textures[Material.normalTexture], *Settings.MaterialSampler);
                        if (Material.metallicRoughnessTexture != UINT64_MAX)    SetUniform(GLTFTexMR, Settings.TextureUnitOffset + 2, Resources.Scene().textures[Material.metallicRoughnessTexture], *Settings.MaterialSampler);
                        if (Material.occlusionTexture != UINT64_MAX)            SetUniform(GLTFTexAO, Settings.TextureUnitOffset + 3, Resources.Scene().textures[Material.occlusionTexture], *Settings.MaterialSampler);
                        if (Material.specularTexture != UINT64_MAX)             SetUniform(GLTFTexSpecular, Settings.TextureUnitOffset + 4, Resources.Scene().textures[Material.specularTexture], *Settings.MaterialSampler);
                        if (Material.emissiveTexture != UINT64_MAX)             SetUniform(GLTFTexEmissive, Settings.TextureUnitOffset + 5, Resources.Scene().textures[Material.emissiveTexture], *Settings.MaterialSampler);
                    }
                    else
                    {
                        if (Material.colorTexture != UINT64_MAX)                SetUniform(GLTFTexColor, Settings.TextureUnitOffset + 0, Resources.Scene().textures[Material.colorTexture]);
                        if (Material.normalTexture != UINT64_MAX)               SetUniform(GLTFTexNormal, Settings.TextureUnitOffset + 1, Resources.Scene().textures[Material.normalTexture]);
                        if (Material.metallicRoughnessTexture != UINT64_MAX)    SetUniform(GLTFTexMR, Settings.TextureUnitOffset + 2, Resources.Scene().textures[Material.metallicRoughnessTexture]);
                        if (Material.occlusionTexture != UINT64_MAX)            SetUniform(GLTFTexAO, Settings.TextureUnitOffset + 3, Resources.Scene().textures[Material.occlusionTexture]);
                        if (Material.specularTexture != UINT64_MAX)             SetUniform(GLTFTexSpecular, Settings.TextureUnitOffset + 4, Resources.Scene().textures[Material.specularTexture]);
                        if (Material.emissiveTexture != UINT64_MAX)             SetUniform(GLTFTexEmissive, Settings.TextureUnitOffset + 5, Resources.Scene().textures[Material.emissiveTexture]);
                    }
                }
            }
        
            if (PreviousMesh == std::numeric_limits<size_t>::max() || PreviousMesh != group.Mesh)
            {
                if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
                {
                    PushDebugMarker(Resources.Scene().meshNames[group.Mesh]);
                }
                
                Bind(Mesh.GetVAO());
                if (Mesh.GetIndexBuffer().has_value())
                {
                    const IndexBuffer& indexBuffer = Mesh.GetIndexBuffer().value();
                    Bind(indexBuffer);
                }
            }
            
            glBindBuffer(GL_DRAW_INDIRECT_BUFFER, Resources.Get<StorageBuffer>(Mesh.GetIndexBuffer().has_value() ? MultiDraw->DrawElementsCommandBuffer : MultiDraw->DrawArraysCommandBuffer).Handle());
            if (Settings.DrawInstanceTransformsBufferBinding >= 0)   SetUniform(Settings.DrawInstanceTransformsBufferBinding, Resources.Get<StorageBuffer>(MultiDraw->TransformsBuffer));
            if (Settings.DrawInstancesBufferBinding >= 0)            SetUniform(Settings.DrawInstancesBufferBinding, Resources.Get<StorageBuffer>(MultiDraw->InstancesBuffer));
            if (Settings.PrepareMultiDrawParamBufferBinding >= 0)    SetUniform(Settings.PrepareMultiDrawParamBufferBinding, Resources.Get<StorageBuffer>(MultiDraw->MultiDrawParamBuffer));
            
            if (Mesh.GetIndexBuffer().has_value())
            {
                // TODO draw multiple vertex groups at once when possible
                // This will require bindless textures and unified uniform buffer extensions enabled in the scene
                
                const IndexBuffer& indexBuffer = Mesh.GetIndexBuffer().value();
                GLCall(glMultiDrawElementsIndirect(ToGLGeometryType(Mesh.GetVertexType()), ToGLIndexType(indexBuffer.GetIndexType()), (void*)0, 1, 0))
            }
            else
            {
                // TODO draw multiple vertex groups at once when possible
                // This will require bindless textures and unified uniform buffer extensions enabled in the scene
                
                GLCall(glMultiDrawArraysIndirect(ToGLGeometryType(Mesh.GetVertexType()), (void*)0, 1, 0))
            }
            
            PreviousMesh = group.Mesh;
            PreviousMaterial = group.Material;
            
            if (i + 1 >= MultiDraw->Groups.size())
            {
                GLCall(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0)) // TODO introduce resource unbind from type and not object
                UnBind(Mesh.GetVAO());
                
                if (Resources.Scene().Extension & Scene::GPUScene::NamedResources)
                {
                    PopDebugMarker(); // Mesh
                    if (Settings.BindMaterial) PopDebugMarker(); // Material
                }
            }
        }
    }

    void MultiDrawGLTFSceneUpdateBuffers(CommandContext& Resources, FrameGraph::MultiDrawContextData* MultiDraw)
    {
        AssertOrError(MultiDraw, "MultiDrawContextData is invalid")
        
        struct MultiDrawInstanceTransform
        {
            Math::Transform4f ModelToWorld, WorldToModel;
        };
        struct MultiDrawInstance
        {
            uint32_t TransformIndex;
            uint32_t MaterialIndex;
            uint32_t VertexGroupIndex;
        };
        
        // Collect transforms
        {
            std::vector<MultiDrawInstanceTransform> Transforms; Transforms.reserve(Resources.Scene().transforms.size());
            for (const Scene::Transform& transform : Resources.Scene().transforms)
            {
                switch (transform.Type)
                {
                case Scene::Transform::Properties:
                    {
                        Math::Transform4f matrix = transform.Value.asProperties.GetTransform();
                        Transforms.push_back({.ModelToWorld = matrix, .WorldToModel = Inverse(matrix)});
                    }
                break;
                                     
                case Scene::Transform::Matrix:
                    Transforms.push_back({.ModelToWorld = transform.Value.asMatrix, .WorldToModel = Inverse(transform.Value.asMatrix)});
                    break;
                
                SWITCH_ENUM_DEFAULT_AS_OUT_OF_RANGE("Unsupported transform type")
                }
            }
            Resources.Get<StorageBuffer>(MultiDraw->TransformsBuffer).Data(Transforms.data(), Transforms.size() * sizeof(MultiDrawInstanceTransform));
        }
        
        // Collect vertex groups
        {
            std::vector<Mesh::VertexGroup> Groups; Groups.reserve(Resources.Scene().meshes.size() * 4u);
            for (const MeshObject& mesh : Resources.Scene().meshes)
            {
                for (const auto & group : mesh.GetGroups())
                {
                    Groups.push_back(group);
                }
            }
            Resources.Get<StorageBuffer>(MultiDraw->VertexGroupsBuffer).Data(Groups.data(), Groups.size() * sizeof(Mesh::VertexGroup));
        }
        
        // Collect instances & group
        {
            std::vector<MultiDrawInstance> Instances; Instances.reserve(Resources.Scene().instances.size());
            for (const Scene::MeshInstance& instance : Resources.Scene().instances)
            {
                Instances.emplace_back();
                Instances.back().TransformIndex = instance.transform;
                Instances.back().MaterialIndex = instance.material;
                Instances.back().VertexGroupIndex = instance.vertexGroup;
            }
            
            Resources.Get<StorageBuffer>(MultiDraw->InstancesBuffer).Data(Instances.data(), Instances.size() * sizeof(MultiDrawInstance));
        }
        
        // Collect groups
        {
            DrawGLTFFilters Filters{}; // No filters
            std::vector<uint32_t> InstanceIDs; InstanceIDs.resize(DrawGLTFElementListSize(Resources, 0, Filters));
            DrawGLTFElementListCollect(Resources, 0, InstanceIDs, Filters);
            DrawGLTFElementListSort(Resources, 0, InstanceIDs, _SP_SortForMultiDrawElements);
            
            size_t GroupsCount = 0;
            size_t CurrentMaterial = std::numeric_limits<size_t>::max(), CurrentMesh = std::numeric_limits<size_t>::max(), CurrentVertexGroup = std::numeric_limits<size_t>::max();
            for (uint32_t InstanceID : InstanceIDs)
            {
                const Scene::MeshInstance& Instance = Resources.Scene().instances[InstanceID];
                
                if (CurrentMaterial != Instance.material || CurrentMesh != Instance.mesh || CurrentVertexGroup != Instance.vertexGroup)
                {
                    CurrentMaterial = Instance.material;
                    CurrentMesh = Instance.mesh;
                    CurrentVertexGroup = Instance.vertexGroup;
                    GroupsCount++;
                }
            }
            GroupsCount++;
            
            MultiDraw->Groups.resize(GroupsCount);
            
            uint32_t biggestGroup = 0;
            if (!(MultiDraw->Groups.empty()))
            {
                GroupsCount = 0;
                CurrentMaterial = std::numeric_limits<size_t>::max(), CurrentMesh = std::numeric_limits<size_t>::max(), CurrentVertexGroup = std::numeric_limits<size_t>::max();
                size_t offset = 0;
                for (size_t i = 0; i < InstanceIDs.size(); i++)
                {
                    uint32_t InstanceID = InstanceIDs[i];
                    const Scene::MeshInstance& Instance = Resources.Scene().instances[InstanceID];
                
                    if (CurrentMaterial != Instance.material || CurrentMesh != Instance.mesh || CurrentVertexGroup != Instance.vertexGroup)
                    {
                        if (CurrentMaterial != std::numeric_limits<size_t>::max())
                        {
                            MultiDraw->Groups[GroupsCount].Mesh = CurrentMesh;
                            MultiDraw->Groups[GroupsCount].Material = CurrentMaterial;
                            MultiDraw->Groups[GroupsCount].VertexGroup = CurrentVertexGroup;
                            MultiDraw->Groups[GroupsCount].GroupOffset = offset;
                            MultiDraw->Groups[GroupsCount].GroupCount = i - offset;
                            
                            biggestGroup = std::max(biggestGroup, MultiDraw->Groups[GroupsCount].GroupCount);
                            
                            ++GroupsCount;
                            offset += i;
                        }
                        
                        CurrentMaterial = Instance.material;
                        CurrentMesh = Instance.mesh;
                    }
                }
                
                MultiDraw->Groups[GroupsCount].Mesh = CurrentMesh;
                MultiDraw->Groups[GroupsCount].Material = CurrentMaterial;
                MultiDraw->Groups[GroupsCount].VertexGroup = CurrentVertexGroup;
                MultiDraw->Groups[GroupsCount].GroupOffset = offset;
                MultiDraw->Groups[GroupsCount].GroupCount = InstanceIDs.size() - offset;
                
                biggestGroup = std::max(biggestGroup, MultiDraw->Groups[GroupsCount].GroupCount);
                
                Resources.Get<StorageBuffer>(MultiDraw->MultiDrawParamBuffer).Data(nullptr, biggestGroup * sizeof(uint32_t));
            }
        }
    }
}

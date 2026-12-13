#pragma once

#include "Modules/FrameGraph/Commands.h"
#include "Rendering/Pipelines.h"
#include "Rendering/Sampler.h"

namespace FrameGraph
{
    struct DrawGLTFFilters
    {
        GLTF::Material::EFlags MaterialFlagsRequire = GLTF::Material::EFlags::None;
        GLTF::Material::EFlags MaterialFlagsExclude = GLTF::Material::EFlags::None;
        
        bool FrustumCulling = true;
    };
    
    enum DrawGLTFSortingProfile
    {
        SP_SortForRenderingShadedElements = 0,
        SP_SortForRenderingDepthBuffer,
        _SP_SortForMultiDrawElements
    };
    
    struct DrawGLTFSettings
    {
        uint8_t TextureUnitOffset = 0;
        const Sampler* MaterialSampler = nullptr;
        
        GLint GLTFMaterialBufferBinding = -1;
        GLint CurrentCameraBufferBinding = -1;
        GLint PreviousCameraBufferBinding = -1;
        
        DrawGLTFFilters Filters;
        
        bool BindMaterial = true;
        
        Location Camera;
    };
    void DrawGLTFScene(const CommandContext& Resources, const Pipeline& Pipeline, const DrawGLTFSettings& Settings, std::span<const uint32_t> InstanceList = {});
    
    // Draw Calls list
    size_t DrawGLTFElementListSize(const CommandContext& Resources, FrameGraph::Location Camera, const DrawGLTFFilters& Filters);
    void DrawGLTFElementListCollect(const CommandContext& Resources, FrameGraph::Location Camera, std::span<uint32_t> InstanceList, const DrawGLTFFilters& Filters);
    void DrawGLTFElementListSort(const CommandContext& Resources, FrameGraph::Location Camera, std::span<uint32_t> InstanceList, DrawGLTFSortingProfile SortProfile);
    
    struct MultiDrawGroup
    {
        uint32_t GroupOffset, GroupCount;
        uint32_t Mesh, Material, VertexGroup;
    };
    
    struct MultiDrawContextData : IContextData
    {
        ~MultiDrawContextData() override = default;
        
        std::vector<MultiDrawGroup> Groups;
        
        // Command buffers
        Location DrawArraysCommandBuffer;
        Location DrawElementsCommandBuffer;
        
        // Scene buffers
        Location TransformsBuffer;
        Location VertexGroupsBuffer;
        Location InstancesBuffer;
        
        // 
        Location MultiDrawParamBuffer;
    };
    
    struct MultiDrawGLTFSettings
    {
        uint8_t TextureUnitOffset = 0;
        const Sampler* MaterialSampler = nullptr;
        
        GLint DrawGLTFMaterialBufferBinding = -1;
        GLint DrawCurrentCameraBufferBinding = -1;
        GLint DrawPreviousCameraBufferBinding = -1;
        GLint DrawInstanceTransformsBufferBinding = -1;
        GLint DrawInstancesBufferBinding = -1;
        GLint DrawMultiDrawParamBufferBinding = -1;
        
        GLint PrepareCurrentCameraBufferBinding = -1;
        GLint PrepareIndirectDrawCommandBufferBinding = -1;
        GLint PrepareInstanceTransformsBufferBinding = -1;
        GLint PrepareInstanceVertexGroupsBufferBinding = -1;
        GLint PrepareInstancesBufferBinding = -1;
        GLint PrepareMultiDrawParamBufferBinding = -1;
        
        DrawGLTFFilters Filters;
        
        bool BindMaterial = true;
        bool UseTextureArrays = false;
        
        Location Camera;
        Location MultiDrawContextData;
    };
    
    void MultiDrawGLTFScene(const CommandContext& Resources, const Pipeline& DrawPipeline, const Pipeline& PreparePipeline, const MultiDrawGLTFSettings& Settings);
    
    void MultiDrawGLTFSceneUpdateBuffers(CommandContext& Resources, FrameGraph::MultiDrawContextData* MultiDraw);
}

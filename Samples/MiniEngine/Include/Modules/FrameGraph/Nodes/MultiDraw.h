#pragma once

#include "Modules/FrameGraph/Commands.h"
#include "Modules/FrameGraph/Helpers/DrawCommands.h"

namespace FrameGraph
{
    class MultiDraw : public ICommand
    {
    public:
        explicit MultiDraw(CommandContext& Resources): 
            ICommand(Resources),
            MultiDrawContextData(Resources.AddContextData<FrameGraph::MultiDrawContextData>("MultiDraw")),
            VUseInstancing(Resources.AddVariable<Bool>("Use Instancing", false))
        {
            FrameGraph::MultiDrawContextData* MultiDraw = dynamic_cast<FrameGraph::MultiDrawContextData*>(Resources.GetContextData(MultiDrawContextData));
            AssertOrError(MultiDraw, "MultiDrawContextData is invalid")
            
            // Scene buffers
            MultiDraw->TransformsBuffer = Resources.Add<StorageBuffer>("Scene MultiDraw Transforms");
            MultiDraw->VertexGroupsBuffer = Resources.Add<StorageBuffer>("Scene MultiDraw Vertex Groups");
            MultiDraw->InstancesBuffer = Resources.Add<StorageBuffer>("Scene MultiDraw Instances");
            
            // Command params buffers
            MultiDraw->DrawArraysCommandBuffer = Resources.Add<StorageBuffer>("Scene MultiDraw Arrays Command");
            MultiDraw->DrawElementsCommandBuffer = Resources.Add<StorageBuffer>("Scene MultiDraw Elements Command");
            
            // Multi Draw Params buffer
            MultiDraw->MultiDrawParamBuffer = Resources.Add<StorageBuffer>("Scene MultiDraw Param Buffer");
        }

    protected:
        void OnReloadShaders(CommandContext& Resources) override {}
        
        void OnUpdate(CommandContext& Resources, double DeltaTime) override
        {
            FrameGraph::MultiDrawContextData* MultiDraw = dynamic_cast<FrameGraph::MultiDrawContextData*>(Resources.GetContextData(MultiDrawContextData));
            AssertOrError(MultiDraw, "MultiDrawContextData is invalid")
            
            // rebake multi draw
            if (Resources.HasChanged<Bool>(VUseInstancing) && Resources.GetValue<bool>(VUseInstancing))
            {
                MultiDrawGLTFSceneUpdateBuffers(Resources, MultiDraw);
            }
        }
        
        void OnExecute(const CommandContext& Resources) override {}

    private:
        Location MultiDrawContextData;
        Location VUseInstancing;
    };
}

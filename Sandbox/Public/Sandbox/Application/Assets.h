#pragma once
#include "WrumCore/ResourceHandling/ResourceID.h"

namespace Wrum
{
    class ResourceManager;

    class Assets
    {
    public:
        void Load(ResourceManager* resourceManager);
        
        ResourceID diffuseMapResource;
        ResourceID roughnessMapResource;
        ResourceID metallicMapResource; 
        ResourceID normalMapResource; 
    
        ResourceID pbrShaderResource;
        ResourceID simpleShaderResource;
        
        ResourceID pbrMaterialResource;
        
        ResourceID simpleMaterialResource;
        
        ResourceID sphereResource;
    };
}

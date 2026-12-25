#include "PCH.h"

#include "Sandbox/Application/Assets.h"

#include "WrumCore/ResourceHandling/ResourceManager.h"

void Wrum::Assets::Load(ResourceManager* resourceManager)
{
    // Shaders
    pbrShaderResource = resourceManager->MakeShaderResource("shaders/pbr.vert", "shaders/pbr.frag");
    resourceManager->LoadShader(pbrShaderResource);
    
    simpleShaderResource = resourceManager->MakeShaderResource("shaders/pbr.vert", "shaders/vertexColor.frag");
    resourceManager->LoadShader(simpleShaderResource);
    
    // Meshes
    sphereResource = resourceManager->MakePrimitiveMeshResource(PrimitiveType::Sphere, Color::RED);
    resourceManager->LoadPrimitiveMesh(sphereResource);

    // Textures
    diffuseMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic3-alb.png");
    roughnessMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic-rough.png");
    metallicMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic-metal.png");
    normalMapResource = resourceManager->MakeTextureResource("../res/textures/scuffed-plastic-normal.png");
    resourceManager->LoadTexture(diffuseMapResource);
    resourceManager->LoadTexture(roughnessMapResource);
    resourceManager->LoadTexture(metallicMapResource);
    resourceManager->LoadTexture(normalMapResource);
    
    // Materials
    
    
    pbrMaterialResource = resourceManager->MakeMaterialResource(pbrShaderResource);
    // TODO: encode shader resource as path and add laod material maybe?
    Material* pbrMaterial = resourceManager->GetMaterial(pbrMaterialResource);
    pbrMaterial->diffuseMapResource = diffuseMapResource;
    pbrMaterial->roughnessMapResource = roughnessMapResource;
    pbrMaterial->metallicMapResource = metallicMapResource;
    pbrMaterial->normalMapResource = normalMapResource;

    simpleMaterialResource = resourceManager->MakeMaterialResource(simpleShaderResource);
}

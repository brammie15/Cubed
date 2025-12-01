#ifndef SCENE_H
#define SCENE_H
#include "VoxelWorld.h"
#include "Rendering/Renderer.h"
#include "Resources/HDRI.h"
#include "Utils/Camera.h"

class Scene
{
public:
    explicit Scene(Device& device, Renderer& renderer);
    ~Scene();

    void Init();
    void Update(float dt);
    void Draw();

    VoxelWorld* GetVoxelWorld() { return voxelWorld.get(); }
    Camera& GetCamera() { return camera; }


private:
    Device& m_device;
    Renderer& m_renderer;

    Camera camera{
        glm::vec3{10.0f, 10.0f, 10.0f},   // position
        glm::vec3{0.0f, -1.0f, 0.0f}     // look direction (down)
    };
    std::unique_ptr<VoxelWorld> voxelWorld;

    std::unique_ptr<HDRI> m_hdri;
};

#endif //SCENE_H

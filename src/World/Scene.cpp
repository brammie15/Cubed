#include "Scene.h"

Scene::Scene(Device& device, Renderer& renderer): m_device{device}, m_renderer{renderer} {
    voxelWorld = std::make_unique<VoxelWorld>(m_device);
    voxelWorld->Init(device);
    camera.setAspectRatio(renderer.GetAspectRatio());
}

void Scene::Init() {
}

void Scene::Update(float dt) {
    camera.Update(dt);
    voxelWorld->UpdateChunks(camera.m_position);
}

void Scene::Draw() {
}

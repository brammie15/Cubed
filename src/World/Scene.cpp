#include "Scene.h"

Scene::Scene(Device& device, Renderer& renderer): m_device{device}, m_renderer{renderer} {
    voxelWorld = std::make_unique<VoxelWorld>(m_device, *this);
    camera.setAspectRatio(renderer.GetAspectRatio());

    m_hdri = std::make_unique<HDRI>(m_device);
    // m_hdri->LoadHDR("resources/circus_arena_4k.hdr");
    // m_hdri->CreateCubeMap();
}

Scene::~Scene() {
    voxelWorld.reset();
}

void Scene::Init() {
}

void Scene::Update(float dt) {
    camera.Update(dt);
    voxelWorld->UpdateChunkStreaming(camera.m_position);
}

void Scene::Draw() {
}

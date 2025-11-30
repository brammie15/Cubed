#ifndef APP_H
#define APP_H

#include "Core/Device.h"
#include "Core/Window.h"
#include "Rendering/Renderer.h"
#include "Rendering/Passes/ForwardPass.h"
#include "World/Scene.h"

class App {
public:
    static constexpr uint32_t WIDTH = 1200;
    static constexpr uint32_t HEIGHT = 1000;

    App();
    ~App();

    void Run();

    void ResizeScreen(VkExtent2D newSize);
private:
    Window m_window{WIDTH, HEIGHT, "Cubed"};
    Device m_device{m_window};
    Renderer m_renderer{m_window, m_device};

    std::unique_ptr<Scene> m_mainScene{};

    std::unique_ptr<ForwardPass> m_forwardPass{};
};

#endif //APP_H

#include "App.h"

#include <thread>

#include "Utils/DeltaTime.h"
#include "Utils/FrameContext.h"

App::App() {
    m_mainScene = std::make_unique<Scene>(m_device, m_renderer);
    m_mainScene->Init();

    m_forwardPass = std::make_unique<ForwardPass>(m_device, m_renderer.getSwapchain(), m_mainScene.get());


    m_renderer.SetResizeCallback([&] (const VkExtent2D newSize) {
        this->ResizeScreen(newSize);
    });
}

App::~App() {
}

void App::Run() {
    while (!m_window.ShouldClose()) {
        DeltaTime::GetInstance().Update();
        const double currentFps = 1.0 / DeltaTime::GetInstance().GetDeltaTime();

        m_window.PollInput();

        if (m_window.isKeyPressed(GLFW_KEY_GRAVE_ACCENT)) {
            if (m_window.isCursorLocked()) {
                m_window.UnlockCursor();
            } else {
                m_window.LockCursor();
            }
        }

        m_mainScene->Update(DeltaTime::GetInstance().GetDeltaTime());

        if (const auto commandBuffer = m_renderer.BeginFrame()) {
            const int frameIndex = m_renderer.GetFrameIndex();
            FrameContext frameContext{
                frameIndex,
                static_cast<float>(DeltaTime::GetInstance().GetDeltaTime()),
                commandBuffer,
                m_mainScene->GetCamera(),
                *m_mainScene,
            };


            m_renderer.beginSwapChainRenderPass(commandBuffer); {
                m_forwardPass->Record(frameContext);
            }
            m_renderer.endSwapChainRenderPass(commandBuffer);

            m_renderer.endFrame();
        }
        const auto sleepTime = DeltaTime::GetInstance().SleepDuration();
        if (sleepTime > std::chrono::nanoseconds(0)) {
            std::this_thread::sleep_for(sleepTime);
        }
    }
    vkDeviceWaitIdle(m_device.device());
}

void App::ResizeScreen(VkExtent2D newSize) {
    m_mainScene->GetCamera().setAspectRatio(static_cast<float>(newSize.width) / static_cast<float>(newSize.height));
    m_forwardPass->Resize(newSize);
}

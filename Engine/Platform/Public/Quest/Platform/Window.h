#pragma once

#include <Quest/Platform/Export.h>

#include <memory>
#include <string>

namespace Quest
{
    struct WindowCreateInfo
    {
        std::string title = "Quest Engine";
        int width = 1920;
        int height = 1080;
    };

    struct WindowSize
    {
        int width = 0;
        int height = 0;

        bool operator==(const WindowSize& other) const = default;
    };

    class QUEST_PLATFORM_EXPORT Window
    {
    public:
        static std::unique_ptr<Window> Create(const WindowCreateInfo& info);
        ~Window();

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        // Call once per frame
        void PollEvents();

        // Returns true once the user closes the window
        bool ShouldClose() const { return m_ShouldClose; }

        // Size in pixels
        WindowSize GetSize() const;

        // Get the raw window handle
        void* GetHandle() const { return m_Handle; }

    private:
        explicit Window(void* handle) : m_Handle(handle) {};

        void* m_Handle = nullptr;
        bool m_ShouldClose = false;
    };
}
# QuestEngine

Modular C++26 game engine. Engine modules are DLLs, and Vulkan is the graphics API for cross-platform support.

## How to work with me
- Walk me through the steps for a task instead of doing it yourself.
- Only edit project files when I explicitly ask you to.
- I'm building some parts myself to learn, such as the logger. Help me write them; don't suggest a library instead.

## Decisions
- **C++26, not C++23.** Set `CMAKE_CXX_STANDARD 26`. Compiler support is incomplete, so check that Clang and GCC both support a C++26 feature before suggesting it.
- **clang-cl is the only supported Windows compiler.** Use the one that comes with Visual Studio, and don't add MSVC (`cl`) presets or workarounds. clang-cl still uses Microsoft's standard library, so check that library for new C++26 library features.
- **The executable is an engine module** (`Engine/Launch`). Game code is a DLL that Launch loads at runtime and never links to.
- **Sandbox is only the test game.** Any other game should be able to take its place.
- **Game DLLs should be hot-reloadable.** The engine owns any state that must survive a reload, and nothing may point into a game DLL after it unloads.
- **The logger is custom, modeled on spdlog.** It has colored console output and sinks, so it can write to the console and a file at once. It uses `std::format`, not fmt. spdlog is temporary and gets removed.
- **RHI resources use intrusive ref counting, like NVRHI.** `Ref<T>` owns and raw pointers borrow. Command buffers hold refs to the resources they use until the GPU finishes, tracked with a timeline semaphore. There is no general deletion queue. The device is a `std::unique_ptr` and must outlive every resource. Game DLLs must not subclass RHI types.

## Conventions
- Each module lives in `Engine/<Module>/` with its own `Public` and `Private` folders.
- Create modules with `quest_add_module()` from `CMake/QuestModule.cmake`.
- Only VulkanRHI may include Vulkan headers.

## Proposed design (open to change)
- **Core:** anything a program without a window would need, such as logging, the module loader, files and math. It depends on no other engine module.
- **Platform:** windows, input and other desktop features. It's the only module that uses SDL3, and its public headers contain no SDL types.
- **Vulkan surface:** Platform wraps `SDL_Vulkan_CreateSurface` for VulkanRHI and forward-declares the Vulkan handle types it needs.
- **Logging:** one logger in Core with shared sinks. Modules define named categories and log with macros, such as `QUEST_INFO(LogVulkan, "...")`.

## Roadmap to the first triangle
1. Build skeleton, Core DLL and Launch
   - 1b. Replace spdlog with the custom logger
2. Runtime module loader, with Sandbox as the first DLL it loads
3. Platform: SDL3 window
4. RHI and VulkanRHI: device, swapchain, clear the screen
5. Triangle, using a Slang shader
6. Engine DLL: move the main loop into it

Hot reload itself comes after the triangle.

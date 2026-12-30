#include <Quest/RHI/GraphicsDevice.h>

#include <Quest/Core/Filesystem/Paths.h>
#include <Quest/Core/Log/Log.h>
#include <Quest/Core/Module/DynamicLibrary.h>

#include <string>

static Quest::LogCategory LogRHI{"RHI"};

#ifdef QUEST_STATIC_RHI
extern "C" Quest::GraphicsDevice* QuestCreateVulkanDevice();
#endif

namespace Quest
{
    std::unique_ptr<GraphicsDevice> CreateGraphicsDevice()
    {
        using CreateFunction = GraphicsDevice*();

#ifdef QUEST_STATIC_RHI
        CreateFunction* create = &QuestCreateVulkanDevice;
#else

        static const DynamicLibrary* library = new DynamicLibrary(
            GetExecutableDirectory() / (std::string("QuestVulkanRHI") + std::string(DynamicLibraryExtension)));

        auto* create = library->GetFunction<CreateFunction>("QuestCreateVulkanDevice");
        if (!create)
        {
            QUEST_ERROR(LogRHI, "Could not find QuestCreateVulkanDevice in QuestVulkanRHI");
            return nullptr;
        }
#endif

        return std::unique_ptr<GraphicsDevice>(create());
    }
}
#include <Quest/Core/Log/LogSink.h>

#include <fstream>
#include <system_error>

namespace Quest
{
    namespace
    {
        class FileSink final : public ILogSink
        {
        public:
            explicit FileSink(std::ofstream file)
                : m_File(std::move(file))
            {
            }

            void Write(const LogRecord& record) override
            {
                m_File << FormatLogRecord(record);
            }

            void Flush() override
            {
                m_File.flush();
            }

        private:
            std::ofstream m_File;
        };
    }

    std::unique_ptr<ILogSink> CreateFileSink(const std::filesystem::path& path)
    {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);

        std::filesystem::path previous = path;
        previous.replace_extension(".previous.log");
        std::filesystem::rename(path, previous, error);

        std::ofstream file(path);
        if (!file)
            return nullptr;

        return std::make_unique<FileSink>(std::move(file));
    }
}
#pragma once

// clang-format off
#include <windows.h>
// clang-format on

#include <format>
#include <mutex>
#include <string_view>

namespace chimera::utils
{
    enum class LogLevel
    {
        Info,
        Warning,
        Error,
        Success,
        Debug
    };

    class Logger
    {
    public:
        static Logger& instance();

        template <typename... Args>
        void info(std::string_view format, Args&&... args)
        {
            log(LogLevel::Info, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void warning(std::string_view format, Args&&... args)
        {
            log(LogLevel::Warning, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void error(std::string_view format, Args&&... args)
        {
            log(LogLevel::Error, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void success(std::string_view format, Args&&... args)
        {
            log(LogLevel::Success, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void debug(std::string_view format, Args&&... args)
        {
            log(LogLevel::Debug, format, std::forward<Args>(args)...);
        }

    private:
        Logger();
        ~Logger();

        template <typename... Args>
        void log(LogLevel level, std::string_view format, Args&&... args)
        {
            std::lock_guard<std::mutex> lock(m_mutex);

            set_console_color(level);
            std::printf("[Chimera] ");

            if constexpr (sizeof...(args) > 0)
            {
                auto formatted = std::vformat(format, std::make_format_args(args...));
                std::printf("%s\n", formatted.c_str());
            }
            else
            {
                std::printf("%.*s\n", static_cast<int>(format.size()), format.data());
            }

            reset_console_color();
            std::fflush(stdout);
        }

        void set_console_color(LogLevel level);
        void reset_console_color();
        void initialize_console();

        std::mutex m_mutex;
        HANDLE m_console_handle;
        WORD m_original_attributes;
    };

// Convenience macros for easier usage
#define CHIMERA_LOG_INFO(...) chimera::utils::Logger::instance().info(__VA_ARGS__)
#define CHIMERA_LOG_WARNING(...) chimera::utils::Logger::instance().warning(__VA_ARGS__)
#define CHIMERA_LOG_ERROR(...) chimera::utils::Logger::instance().error(__VA_ARGS__)
#define CHIMERA_LOG_SUCCESS(...) chimera::utils::Logger::instance().success(__VA_ARGS__)
#define CHIMERA_LOG_DEBUG(...) chimera::utils::Logger::instance().debug(__VA_ARGS__)

} // namespace chimera::utils

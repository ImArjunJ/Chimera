#include "chimera/utils/logger.hpp"

// clang-format off
#include <consoleapi3.h>
#include <windows.h>
// clang-format on

#include <fcntl.h>
#include <io.h>

namespace chimera::utils
{
    Logger& Logger::instance()
    {
        static Logger instance;
        return instance;
    }

    Logger::Logger() : m_console_handle(nullptr), m_original_attributes(0)
    {
        initialize_console();
    }

    Logger::~Logger()
    {
        if (m_console_handle)
        {
            SetConsoleTextAttribute(m_console_handle, m_original_attributes);
        }
    }

    void Logger::set_console_color(LogLevel level)
    {
        if (!m_console_handle)
            return;

        WORD attributes = m_original_attributes;

        switch (level)
        {
        case LogLevel::Info:
            attributes = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Cyan
            break;
        case LogLevel::Warning:
            attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Yellow
            break;
        case LogLevel::Error:
            attributes = FOREGROUND_RED | FOREGROUND_INTENSITY; // Bright Red
            break;
        case LogLevel::Success:
            attributes = FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Bright Green
            break;
        case LogLevel::Debug:
            attributes = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY; // Magenta
            break;
        }

        SetConsoleTextAttribute(m_console_handle, attributes);
    }

    void Logger::reset_console_color()
    {
        if (m_console_handle)
        {
            SetConsoleTextAttribute(m_console_handle, m_original_attributes);
        }
    }

    void Logger::initialize_console()
    {
        if (GetConsoleWindow())
        {
            m_console_handle = GetStdHandle(STD_OUTPUT_HANDLE);
        }
        else
        {
            AllocConsole();
            freopen_s(reinterpret_cast<FILE**>(stdout), "CONOUT$", "w", stdout);
            m_console_handle = GetStdHandle(STD_OUTPUT_HANDLE);
        }

        if (m_console_handle && m_console_handle != INVALID_HANDLE_VALUE)
        {
            CONSOLE_SCREEN_BUFFER_INFO csbi;
            if (GetConsoleScreenBufferInfo(m_console_handle, &csbi))
            {
                m_original_attributes = csbi.wAttributes;
            }

            // Enable ANSI escape sequences
            DWORD console_mode;
            if (GetConsoleMode(m_console_handle, &console_mode))
            {
                console_mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
                SetConsoleMode(m_console_handle, console_mode);
            }
        }
    }

} // namespace chimera::utils

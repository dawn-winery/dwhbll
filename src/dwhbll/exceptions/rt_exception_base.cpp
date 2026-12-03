#include <dwhbll/exceptions/rt_exception_base.h>

#include <filesystem>
#include <iostream>
#include <sstream>
#include <version>

#include <cxxabi.h>
#include <dwhbll/debug/debug.h>

namespace dwhbll::exceptions {
    void prettyprint_rtexcept(std::stringstream& ss, const rt_exception_base& exception);

    void prettyprint_stdexcept(std::stringstream& ss, const std::exception& exception) {
        ss << debug::demangle(typeid(exception).name()) << ": " << exception.what() << std::endl;
        try {
            std::rethrow_if_nested(exception);
        } catch (const rt_exception_base& base) {
            ss << "With nested exception: " << std::endl;
            prettyprint_rtexcept(ss, base);
        } catch (const std::exception& e) {
            ss << "With nested exception: " << std::endl;
            prettyprint_stdexcept(ss, e);
        }
    }

    void prettyprint_rtexcept(std::stringstream& ss, const rt_exception_base& exception) {
        ss << debug::demangle(typeid(exception).name()) << ": " << exception.what() << std::endl;
        ss << exception.get_prettyprint_trace();
        try {
            std::rethrow_if_nested(exception);
        } catch (const rt_exception_base& base) {
            ss << "With nested exception: " << std::endl;
            prettyprint_rtexcept(ss, base);
        } catch (const std::exception& e) {
            ss << "With nested exception: " << std::endl;
            prettyprint_stdexcept(ss, e);
        }
    }

    const bool autotraceprint_initd = [] {
        std::set_terminate(rt_exception_base::traceback_terminate_handler);
        return true;
    }();

    void rt_exception_base::populate_trace() {
#ifdef __cpp_lib_stacktrace
        trace = std::stacktrace::current();
#endif
    }

    std::string rt_exception_base::get_prettyprint_trace() const {
#ifdef __cpp_lib_stacktrace
        std::stringstream stream;
        stream << "Traceback (most recent call first):" << "\n";

        for(auto& entry : trace) {
            const auto function = entry.description().substr(0, entry.description().find("("));

            std::string sourcePosition;
            if (entry.source_file().size() > 0) {
                const auto sourcePath = std::filesystem::path(entry.source_file());
                const auto relativePath = sourcePath.lexically_relative(std::filesystem::current_path());
#if __cpp_lib_format_path >= 202506L
                const auto filename = relativePath.display_string().starts_with("../..") ? sourcePath : relativePath;
#else
                const auto filename = relativePath.string().starts_with("../..") ? sourcePath : relativePath;
#endif
                sourcePosition = std::format(
                        "{} at {}:{}",
                        function.data(), filename.string(), entry.source_line());
            } else if (!function.empty()) {
                sourcePosition = function;
            } else if (!entry.description().empty()) {
                sourcePosition = entry.description();
            } else {
                sourcePosition = "???";
            }

            const auto info = std::format(
                    "[{:#018x}] {}\n",
                    reinterpret_cast<std::uintptr_t>(entry.native_handle()), sourcePosition.data());
            stream << (info);
        }

        return stream.str();
#else
        return "Traceback unavailable.\n";
#endif
    }

    void rt_exception_base::trace_to_stderr() const {
        std::cerr << get_prettyprint_trace() << std::endl;
    }

    void rt_exception_base::traceback_terminate_handler() {
        if (auto ptr = std::current_exception(); ptr != nullptr) {
            // we are exiting with an exception.
            std::stringstream ss;
            ss << "Terminating with an uncaught exception!" << std::endl;
            try {
                std::rethrow_exception(ptr);
            } catch (const rt_exception_base& base) {
                prettyprint_rtexcept(ss, base);
            } catch (const std::exception& e) {
                prettyprint_stdexcept(ss, e);
            }

            std::cerr << ss.str() << std::endl;
        }
    }
}

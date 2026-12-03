#include <dwhbll/files/binary_file.h>

#include <dwhbll/debug/debug.h>
#include <dwhbll/console/logging.h>

#include <cerrno>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

namespace dwhbll::files {
    stl_ext::errno_result<stl_ext::UNIT> binary_file::load(const std::filesystem::path &path) {
        if (file) {
#if __cpp_lib_format_path >= 202506L
            console::warn("There is already a file loaded?! Unloading before loading {}", path.display_string());
#else
            console::warn("There is already a file loaded?! Unloading before loading {}", path.string());
#endif
            unload();
        }

#ifdef _WIN32
        HANDLE fd = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (fd == INVALID_HANDLE_VALUE) {
            const auto error = GetLastError();
            return stl_ext::Err(error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND
                                    ? ENOENT : EIO);
        }

        LARGE_INTEGER size;
        if (!GetFileSizeEx(fd, &size)) {
            CloseHandle(fd);
            return stl_ext::Err(EIO);
        }
        if (!std::in_range<std::size_t>(size.QuadPart)) {
            CloseHandle(fd);
            return stl_ext::Err(EOVERFLOW);
        }
        if (size.QuadPart == 0) {
            CloseHandle(fd);
            return stl_ext::Ok();
        }

        HANDLE mapping = CreateFileMappingW(fd, nullptr, PAGE_READONLY, 0, 0, nullptr);
        CloseHandle(fd);
        if (!mapping)
            return stl_ext::Err(EIO);

        const auto length = static_cast<std::size_t>(size.QuadPart);
        void* view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, length);
        CloseHandle(mapping);
        if (!view)
            return stl_ext::Err(EIO);

        file = static_cast<std::uint8_t*>(view);
        len = length;
#else
#if __cpp_lib_format_path >= 202506L
        auto fname = path.display_string();
#else
        auto fname = path.string();
#endif
        int fd = ::open(fname.c_str(), O_RDONLY);

        if (fd == -1)
            return stl_ext::Err(errno);

        struct stat st{};
        if (fstat(fd, &st) == -1)
            return stl_ext::Err(errno);

        len = st.st_size;

        void* mapping = mmap(
            nullptr,
            len,
            PROT_READ,
            MAP_SHARED,
            fd,
            0
        );

        close(fd);

        if (mapping == MAP_FAILED)
            return stl_ext::Err(errno);

        file = static_cast<std::uint8_t*>(mapping);
#endif

        return stl_ext::Ok();
    }

    void binary_file::unload() {
        if (!file)
            return;

#ifdef _WIN32
        UnmapViewOfFile(file);
#else
        munmap(file, len);
#endif

        file = nullptr;
        len = 0;
    }

    binary_file::binary_file() {}

    binary_file::binary_file(const std::filesystem::path &path) {
        if (load(path).is_err())
#if __cpp_lib_format_path >= 202506L
            console::warn("Failed to load file {}", path.display_string());
#else
            console::warn("Failed to load file {}", path.string());
#endif
    }

    stl_ext::errno_result<binary_file> binary_file::open(const std::filesystem::path &path) {
        binary_file result;
        auto loaded = result.load(path);
        if (loaded.is_err())
            return stl_ext::Err(loaded.unwrap_err());
        return stl_ext::Ok(std::move(result));
    }

    binary_file::~binary_file() {
        unload();
    }

    binary_file::binary_file(binary_file &&other) noexcept : file(other.file),
        len(other.len) {
        other.file = nullptr;
        other.len = 0;
    }

    binary_file & binary_file::operator=(binary_file &&other) noexcept {
        if (this == &other)
            return *this;
        unload();
        file = other.file;
        len = other.len;
        other.file = nullptr;
        other.len = 0;
        return *this;
    }
}

#pragma once

#include <sixm/exports.h>
#include <sixm/types.hpp>
#include <sixm/result.hpp>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <fstream>
#include <memory>

namespace sixm {

// -----------------------------------------------------------------------------
// Filesystem Utilities (Cross-Platform, Game-Aware)
// -----------------------------------------------------------------------------
namespace fs {

// Path handling
[[nodiscard]] SIXM_SHARED_API std::filesystem::path NormalizePath(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API std::filesystem::path MakeAbsolute(std::string_view path, std::string_view base = "") noexcept;
[[nodiscard]] SIXM_SHARED_API std::string ToUtf8(const std::filesystem::path& path) noexcept;

// File operations
[[nodiscard]] SIXM_SHARED_API Result<std::string> ReadFile(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<std::vector<uint8>> ReadFileBinary(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> WriteFile(std::string_view path, std::string_view content) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> WriteFileBinary(std::string_view path, const void* data, size_t size) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> AppendFile(std::string_view path, std::string_view content) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> CopyFile(std::string_view src, std::string_view dst, bool overwrite = true) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> MoveFile(std::string_view src, std::string_view dst) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> DeleteFile(std::string_view path) noexcept;

// Directory operations
[[nodiscard]] SIXM_SHARED_API Result<void> CreateDirectory(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> CreateDirectories(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<void> DeleteDirectory(std::string_view path, bool recursive = false) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<std::vector<std::filesystem::path>> ListDirectory(std::string_view path, bool recursive = false) noexcept;
[[nodiscard]] SIXM_SHARED_API Result<std::vector<std::filesystem::path>> Glob(std::string_view pattern) noexcept;

// File info
[[nodiscard]] SIXM_SHARED_API bool Exists(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API bool IsFile(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API bool IsDirectory(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API uint64 FileSize(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API std::chrono::system_clock::time_point LastWriteTime(std::string_view path) noexcept;
[[nodiscard]] SIXM_SHARED_API std::string FileHash(std::string_view path, std::string_view algo = "sha256") noexcept;

// Game-specific paths (GTA VI / SixM)
[[nodiscard]] SIXM_SHARED_API std::filesystem::path GetGameRoot() noexcept;
[[nodiscard]] SIXM_SHARED_API std::filesystem::path GetSixMRoot() noexcept;
[[nodiscard]] SIXM_SHARED_API std::filesystem::path GetResourcesPath() noexcept;
[[nodiscard]] SIXM_SHARED_API std::filesystem::path GetCachePath() noexcept;
[[nodiscard]] SIXM_SHARED_API std::filesystem::path GetLogsPath() noexcept;
[[nodiscard]] SIXM_SHARED_API std::filesystem::path GetCrashDumpsPath() noexcept;

} // namespace fs

// -----------------------------------------------------------------------------
// VFS (Virtual File System) - For Resource Loading
// Mirrors FiveM's citizen:/ protocol
// -----------------------------------------------------------------------------
class SIXM_SHARED_API IVfs {
public:
    virtual ~IVfs() = default;

    [[nodiscard]] virtual Result<std::vector<uint8>> ReadFile(std::string_view path) = 0;
    [[nodiscard]] virtual bool Exists(std::string_view path) = 0;
    [[nodiscard]] virtual std::vector<std::string> ListFiles(std::string_view prefix) = 0;
    [[nodiscard]] virtual std::string ResolvePath(std::string_view path) = 0;
};

class SIXM_SHARED_API VfsManager {
    std::unordered_map<std::string, std::unique_ptr<IVfs>> mounts_;
    std::mutex mutex_;

public:
    static VfsManager& Instance() noexcept;

    void Mount(std::string_view prefix, std::unique_ptr<IVfs> vfs) noexcept;
    void Unmount(std::string_view prefix) noexcept;

    [[nodiscard]] Result<std::vector<uint8>> ReadFile(std::string_view path) noexcept;
    [[nodiscard]] bool Exists(std::string_view path) noexcept;
    [[nodiscard]] std::vector<std::string> ListFiles(std::string_view prefix) noexcept;
    [[nodiscard]] std::string ResolvePath(std::string_view path) noexcept;
};

// -----------------------------------------------------------------------------
// Resource File System (sixm:/resource-name/...)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ResourceVfs : public IVfs {
    std::filesystem::path resource_root_;

public:
    explicit ResourceVfs(std::filesystem::path root) noexcept : resource_root_(std::move(root)) {}
    [[nodiscard]] Result<std::vector<uint8>> ReadFile(std::string_view path) override;
    [[nodiscard]] bool Exists(std::string_view path) override;
    [[nodiscard]] std::vector<std::string> ListFiles(std::string_view prefix) override;
    [[nodiscard]] std::string ResolvePath(std::string_view path) override;
};

// -----------------------------------------------------------------------------
// Archive VFS (.rpf, .sixm packages)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API ArchiveVfs : public IVfs {
    // TODO: Implement RPF/SevenM package reading
public:
    explicit ArchiveVfs(std::filesystem::path archive_path);
    [[nodiscard]] Result<std::vector<uint8>> ReadFile(std::string_view path) override;
    [[nodiscard]] bool Exists(std::string_view path) override;
    [[nodiscard]] std::vector<std::string> ListFiles(std::string_view prefix) override;
    [[nodiscard]] std::string ResolvePath(std::string_view path) override;
};

// -----------------------------------------------------------------------------
// Scoped File Handle (RAII)
// -----------------------------------------------------------------------------
class SIXM_SHARED_API FileHandle {
    std::fstream stream_;
    std::filesystem::path path_;

public:
    FileHandle() = default;
    explicit FileHandle(std::filesystem::path path, std::ios::openmode mode = std::ios::in | std::ios::out | std::ios::binary)
        : stream_(path, mode), path_(std::move(path)) {}

    FileHandle(FileHandle&& other) noexcept = default;
    FileHandle& operator=(FileHandle&& other) noexcept = default;

    ~FileHandle() { if (stream_.is_open()) stream_.close(); }

    [[nodiscard]] bool IsOpen() const noexcept { return stream_.is_open(); }
    [[nodiscard]] std::fstream& Stream() noexcept { return stream_; }
    [[nodiscard]] const std::filesystem::path& Path() const noexcept { return path_; }

    [[nodiscard]] Result<size_t> Read(void* buffer, size_t size) noexcept;
    [[nodiscard]] Result<size_t> Write(const void* buffer, size_t size) noexcept;
    [[nodiscard]] Result<void> Seek(int64 offset, std::ios::seekdir way = std::ios::beg) noexcept;
    [[nodiscard]] Result<uint64> Tell() noexcept;
    [[nodiscard]] Result<uint64> Size() noexcept;
};

} // namespace sixm
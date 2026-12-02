#include <sixm/fs.hpp>
#include <sixm/hash.hpp>
#include <fstream>
#include <filesystem>
#include <system_error>
#include <openssl/sha.h>
#include <openssl/md5.h>
#include <iomanip>
#include <sstream>

namespace sixm {

namespace fs {

std::filesystem::path NormalizePath(std::string_view path) noexcept {
    std::filesystem::path p(path);
    return p.lexically_normal();
}

std::filesystem::path MakeAbsolute(std::string_view path, std::string_view base) noexcept {
    std::filesystem::path p(path);
    if (p.is_absolute()) return p.lexically_normal();

    std::filesystem::path b(base.empty() ? std::filesystem::current_path() : base);
    return (b / p).lexically_normal();
}

std::string ToUtf8(const std::filesystem::path& path) noexcept {
    return path.string(); // On Windows, this returns UTF-8 in C++17+
}

Result<std::string> ReadFile(std::string_view path) noexcept {
    std::ifstream file(path.data(), std::ios::binary | std::ios::ate);
    if (!file) return ErrorCode::NotFound;

    size_t size = file.tellg();
    file.seekg(0);

    std::string content;
    content.resize(size);
    file.read(content.data(), size);

    if (!file) return ErrorCode::Unknown;
    return content;
}

Result<std::vector<uint8>> ReadFileBinary(std::string_view path) noexcept {
    std::ifstream file(path.data(), std::ios::binary | std::ios::ate);
    if (!file) return ErrorCode::NotFound;

    size_t size = file.tellg();
    file.seekg(0);

    std::vector<uint8> data(size);
    file.read(reinterpret_cast<char*>(data.data()), size);

    if (!file) return ErrorCode::Unknown;
    return data;
}

Result<void> WriteFile(std::string_view path, std::string_view content) noexcept {
    std::ofstream file(path.data(), std::ios::binary | std::ios::trunc);
    if (!file) return ErrorCode::PermissionDenied;

    file.write(content.data(), content.size());
    if (!file) return ErrorCode::Unknown;
    return Success();
}

Result<void> WriteFileBinary(std::string_view path, const void* data, size_t size) noexcept {
    std::ofstream file(path.data(), std::ios::binary | std::ios::trunc);
    if (!file) return ErrorCode::PermissionDenied;

    file.write(static_cast<const char*>(data), size);
    if (!file) return ErrorCode::Unknown;
    return Success();
}

Result<void> AppendFile(std::string_view path, std::string_view content) noexcept {
    std::ofstream file(path.data(), std::ios::binary | std::ios::app);
    if (!file) return ErrorCode::PermissionDenied;

    file.write(content.data(), content.size());
    if (!file) return ErrorCode::Unknown;
    return Success();
}

Result<void> CopyFile(std::string_view src, std::string_view dst, bool overwrite) noexcept {
    std::error_code ec;
    std::filesystem::copy_file(src, dst,
        overwrite ? std::filesystem::copy_options::overwrite_existing
                  : std::filesystem::copy_options::none, ec);
    if (ec) return ErrorCode::Unknown;
    return Success();
}

Result<void> MoveFile(std::string_view src, std::string_view dst) noexcept {
    std::error_code ec;
    std::filesystem::rename(src, dst, ec);
    if (ec) return ErrorCode::Unknown;
    return Success();
}

Result<void> DeleteFile(std::string_view path) noexcept {
    std::error_code ec;
    std::filesystem::remove(path, ec);
    if (ec) return ErrorCode::Unknown;
    return Success();
}

Result<void> CreateDirectory(std::string_view path) noexcept {
    std::error_code ec;
    std::filesystem::create_directory(path, ec);
    if (ec) return ErrorCode::Unknown;
    return Success();
}

Result<void> CreateDirectories(std::string_view path) noexcept {
    std::error_code ec;
    std::filesystem::create_directories(path, ec);
    if (ec) return ErrorCode::Unknown;
    return Success();
}

Result<void> DeleteDirectory(std::string_view path, bool recursive) noexcept {
    std::error_code ec;
    if (recursive) {
        std::filesystem::remove_all(path, ec);
    } else {
        std::filesystem::remove(path, ec);
    }
    if (ec) return ErrorCode::Unknown;
    return Success();
}

Result<std::vector<std::filesystem::path>> ListDirectory(std::string_view path, bool recursive) noexcept {
    std::vector<std::filesystem::path> result;
    std::error_code ec;

    if (recursive) {
        for (auto& entry : std::filesystem::recursive_directory_iterator(path, ec)) {
            if (!ec) result.push_back(entry.path());
        }
    } else {
        for (auto& entry : std::filesystem::directory_iterator(path, ec)) {
            if (!ec) result.push_back(entry.path());
        }
    }

    if (ec) return ErrorCode::Unknown;
    return result;
}

Result<std::vector<std::filesystem::path>> Glob(std::string_view pattern) noexcept {
    // Simple glob - delegate to filesystem
    std::vector<std::filesystem::path> result;
    // TODO: Implement proper glob matching
    return result;
}

bool Exists(std::string_view path) noexcept {
    std::error_code ec;
    return std::filesystem::exists(path, ec);
}

bool IsFile(std::string_view path) noexcept {
    std::error_code ec;
    return std::filesystem::is_regular_file(path, ec);
}

bool IsDirectory(std::string_view path) noexcept {
    std::error_code ec;
    return std::filesystem::is_directory(path, ec);
}

uint64 FileSize(std::string_view path) noexcept {
    std::error_code ec;
    return std::filesystem::file_size(path, ec);
}

std::chrono::system_clock::time_point LastWriteTime(std::string_view path) noexcept {
    std::error_code ec;
    auto ftime = std::filesystem::last_write_time(path, ec);
    if (ec) return {};
    return std::chrono::clock_cast<std::chrono::system_clock>(ftime);
}

std::string FileHash(std::string_view path, std::string_view algo) noexcept {
    auto data = ReadFileBinary(path);
    if (!data) return "";

    unsigned char hash[SHA256_DIGEST_LENGTH];
    std::string hex;

    if (algo == "md5") {
        unsigned char md5_hash[MD5_DIGEST_LENGTH];
        MD5(data->data(), data->size(), md5_hash);
        hex.resize(MD5_DIGEST_LENGTH * 2);
        for (int i = 0; i < MD5_DIGEST_LENGTH; ++i) {
            sprintf(&hex[i * 2], "%02x", md5_hash[i]);
        }
    } else {
        SHA256(data->data(), data->size(), hash);
        hex.resize(SHA256_DIGEST_LENGTH * 2);
        for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
            sprintf(&hex[i * 2], "%02x", hash[i]);
        }
    }

    return hex;
}

// -----------------------------------------------------------------------------
// Game-Specific Paths
// -----------------------------------------------------------------------------
std::filesystem::path GetGameRoot() noexcept {
    // TODO: Detect GTA VI installation path
    // Steam: ~/Steam/steamapps/common/GTA VI
    // Epic: ~/Epic Games/GTAVI
    // Rockstar: ~/Rockstar Games/GTA VI
    return {};
}

std::filesystem::path GetSixMRoot() noexcept {
    // SixM installation root
    char* base = nullptr;
    size_t len = 0;
    _dupenv_s(&base, &len, "SIXM_ROOT");
    if (base) {
        std::filesystem::path p(base);
        free(base);
        return p;
    }
    return std::filesystem::current_path();
}

std::filesystem::path GetResourcesPath() noexcept {
    return GetSixMRoot() / "resources";
}

std::filesystem::path GetCachePath() noexcept {
    return GetSixMRoot() / "cache";
}

std::filesystem::path GetLogsPath() noexcept {
    return GetSixMRoot() / "logs";
}

std::filesystem::path GetCrashDumpsPath() noexcept {
    return GetSixMRoot() / "crashdumps";
}

} // namespace fs

// -----------------------------------------------------------------------------
// VFS Implementation
// -----------------------------------------------------------------------------
VfsManager& VfsManager::Instance() noexcept {
    static VfsManager instance;
    return instance;
}

void VfsManager::Mount(std::string_view prefix, std::unique_ptr<IVfs> vfs) noexcept {
    std::lock_guard lock(mutex_);
    mounts_[std::string(prefix)] = std::move(vfs);
}

void VfsManager::Unmount(std::string_view prefix) noexcept {
    std::lock_guard lock(mutex_);
    mounts_.erase(std::string(prefix));
}

Result<std::vector<uint8>> VfsManager::ReadFile(std::string_view path) noexcept {
    std::lock_guard lock(mutex_);

    for (auto& [prefix, vfs] : mounts_) {
        if (StartsWith(path, prefix)) {
            std::string_view subpath = path.substr(prefix.size());
            return vfs->ReadFile(subpath);
        }
    }
    return ErrorCode::NotFound;
}

bool VfsManager::Exists(std::string_view path) noexcept {
    std::lock_guard lock(mutex_);

    for (auto& [prefix, vfs] : mounts_) {
        if (StartsWith(path, prefix)) {
            std::string_view subpath = path.substr(prefix.size());
            return vfs->Exists(subpath);
        }
    }
    return false;
}

std::vector<std::string> VfsManager::ListFiles(std::string_view prefix) noexcept {
    std::lock_guard lock(mutex_);

    std::vector<std::string> result;
    for (auto& [mount_prefix, vfs] : mounts_) {
        if (StartsWith(prefix, mount_prefix)) {
            std::string_view subpath = prefix.substr(mount_prefix.size());
            auto files = vfs->ListFiles(subpath);
            result.insert(result.end(), files.begin(), files.end());
        }
    }
    return result;
}

std::string VfsManager::ResolvePath(std::string_view path) noexcept {
    std::lock_guard lock(mutex_);

    for (auto& [prefix, vfs] : mounts_) {
        if (StartsWith(path, prefix)) {
            std::string_view subpath = path.substr(prefix.size());
            return vfs->ResolvePath(subpath);
        }
    }
    return "";
}

// -----------------------------------------------------------------------------
// ResourceVfs
// -----------------------------------------------------------------------------
Result<std::vector<uint8>> ResourceVfs::ReadFile(std::string_view path) noexcept {
    std::filesystem::path full = resource_root_ / path;
    return fs::ReadFileBinary(full.string());
}

bool ResourceVfs::Exists(std::string_view path) noexcept {
    std::filesystem::path full = resource_root_ / path;
    return fs::Exists(full.string());
}

std::vector<std::string> ResourceVfs::ListFiles(std::string_view prefix) noexcept {
    std::filesystem::path full = resource_root_ / prefix;
    auto result = fs::ListDirectory(full.string(), true);
    if (!result) return {};

    std::vector<std::string> files;
    for (auto& p : *result) {
        files.push_back(fs::ToUtf8(p.lexically_relative(resource_root_)));
    }
    return files;
}

std::string ResourceVfs::ResolvePath(std::string_view path) noexcept {
    std::filesystem::path full = resource_root_ / path;
    return fs::ToUtf8(full);
}

// -----------------------------------------------------------------------------
// FileHandle
// -----------------------------------------------------------------------------
Result<size_t> FileHandle::Read(void* buffer, size_t size) noexcept {
    if (!stream_.is_open()) return ErrorCode::InvalidArgument;
    stream_.read(static_cast<char*>(buffer), size);
    return stream_.gcount();
}

Result<size_t> FileHandle::Write(const void* buffer, size_t size) noexcept {
    if (!stream_.is_open()) return ErrorCode::InvalidArgument;
    stream_.write(static_cast<const char*>(buffer), size);
    return stream_.good() ? size : ErrorCode::Unknown;
}

Result<void> FileHandle::Seek(int64 offset, std::ios::seekdir way) noexcept {
    if (!stream_.is_open()) return ErrorCode::InvalidArgument;
    stream_.seekg(offset, way);
    stream_.seekp(offset, way);
    return stream_.good() ? Success() : ErrorCode::Unknown;
}

Result<uint64> FileHandle::Tell() noexcept {
    if (!stream_.is_open()) return ErrorCode::InvalidArgument;
    return static_cast<uint64>(stream_.tellg());
}

Result<uint64> FileHandle::Size() noexcept {
    if (!stream_.is_open()) return ErrorCode::InvalidArgument;
    auto pos = stream_.tellg();
    stream_.seekg(0, std::ios::end);
    auto end = stream_.tellg();
    stream_.seekg(pos);
    return static_cast<uint64>(end);
}

// -----------------------------------------------------------------------------
// Memory Functions
// -----------------------------------------------------------------------------
void* mem::AlignedAlloc(size_t size, size_t alignment) noexcept {
    return std::aligned_alloc(alignment, size);
}

void* mem::AlignedRealloc(void* ptr, size_t size, size_t alignment) noexcept {
    void* new_ptr = AlignedAlloc(size, alignment);
    if (new_ptr && ptr) {
        // We don't know the old size, so copy minimum
        std::memcpy(new_ptr, ptr, size);
    }
    AlignedFree(ptr);
    return new_ptr;
}

void mem::AlignedFree(void* ptr) noexcept {
    std::free(ptr);
}

void mem::ZeroMemory(void* ptr, size_t size) noexcept {
    std::memset(ptr, 0, size);
}

void mem::CopyMemory(void* dst, const void* src, size_t size) noexcept {
    std::memcpy(dst, src, size);
}

void mem::MoveMemory(void* dst, const void* src, size_t size) noexcept {
    std::memmove(dst, src, size);
}

int mem::CompareMemory(const void* a, const void* b, size_t size) noexcept {
    return std::memcmp(a, b, size);
}

void* mem::FindPattern(const uint8* data, size_t size, std::string_view pattern, std::string_view mask) noexcept {
    // Simple pattern: "48 8B 05 ?? ?? ?? ??"
    // Mask: "xx????"
    // TODO: Implement full pattern scanner
    return nullptr;
}

std::vector<void*> mem::FindAllPatterns(const uint8* data, size_t size, std::string_view pattern, std::string_view mask) noexcept {
    return {};
}

} // namespace sixm
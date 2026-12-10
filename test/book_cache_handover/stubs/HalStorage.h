#pragma once

// Storage on the real filesystem (a temporary folder), with just what
// BookCacheHandover uses. failRenameFrom makes one rename fail.

#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>

class HalFile {
 public:
  HalFile() = default;
  explicit HalFile(std::filesystem::path path) : path_(std::move(path)), open_(true) {}

  explicit operator bool() const { return open_; }
  bool isDirectory() const { return open_ && std::filesystem::is_directory(path_); }

  HalFile openNextFile() {
    if (!isDirectory()) return {};
    std::error_code error;
    std::filesystem::directory_iterator it(path_, error);
    for (size_t i = 0; i < next_ && it != std::filesystem::directory_iterator(); ++i) ++it;
    if (error || it == std::filesystem::directory_iterator()) return {};
    ++next_;
    return HalFile(it->path());
  }

  size_t getName(char* out, size_t size) const {
    const std::string name = path_.filename().string();
    if (name.size() >= size) return 0;  // like SdFat: no name when it doesn't fit
    std::memcpy(out, name.c_str(), name.size() + 1);
    return name.size();
  }

  uint32_t modificationTime() const {
    std::error_code error;
    const auto time = std::filesystem::last_write_time(path_, error);
    if (error) return 0;
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::seconds>(time.time_since_epoch()).count());
  }

  bool close() {
    open_ = false;
    return true;
  }

 private:
  std::filesystem::path path_;
  bool open_ = false;
  size_t next_ = 0;
};

class HalStorage {
 public:
  static HalStorage& getInstance() {
    static HalStorage instance;
    return instance;
  }

  std::string failRenameFrom;

  bool exists(const char* path) const { return std::filesystem::exists(path); }
  bool mkdir(const char* path) { return std::filesystem::create_directories(path); }
  bool removeDir(const char* path) {
    std::error_code error;
    return std::filesystem::remove_all(path, error) > 0 && !error;
  }
  bool rename(const char* from, const char* to) {
    if (from == failRenameFrom) {
      failRenameFrom.clear();
      return false;
    }
    std::error_code error;
    std::filesystem::rename(from, to, error);
    return !error;
  }
  HalFile open(const char* path) { return exists(path) ? HalFile(path) : HalFile(); }
  bool openFileForRead(const char*, const std::string& path, HalFile& file) {
    if (!std::filesystem::is_regular_file(path)) return false;
    file = HalFile(path);
    return true;
  }
};

#define Storage HalStorage::getInstance()

#include "BookCacheHandover.h"

#include <HalStorage.h>
#include <Logging.h>

#include <cstring>
#include <vector>

namespace BookCacheHandover {

bool isSameBook(const char* name, const std::string& stem) {
  if (!name || stem.empty() || std::strncmp(name, stem.c_str(), stem.size()) != 0) {
    return false;
  }
  const char next = name[stem.size()];
  return next == '\0' || next == '_';
}

void adoptPrevious(const std::string& newCachePath) {
  const size_t slash = newCachePath.find_last_of('/');
  if (slash == std::string::npos) return;
  const std::string parent = newCachePath.substr(0, slash);
  const std::string ownName = newCachePath.substr(slash + 1);

  // "epub_<path hash>" is everything before the second '_'.
  const size_t firstUnderscore = ownName.find('_');
  const size_t stemEnd =
      firstUnderscore == std::string::npos ? std::string::npos : ownName.find('_', firstUnderscore + 1);
  if (stemEnd == std::string::npos) return;
  const std::string stem = ownName.substr(0, stemEnd);

  // Collect first: the directory must not change while it is being listed.
  std::vector<std::string> previous;
  HalFile dir = Storage.open(parent.empty() ? "/" : parent.c_str());
  if (!dir || !dir.isDirectory()) return;
  char name[128];
  for (auto entry = dir.openNextFile(); entry; entry = dir.openNextFile()) {
    const bool isDir = entry.isDirectory();
    const size_t length = entry.getName(name, sizeof(name));
    entry.close();
    if (!isDir || length == 0 || length >= sizeof(name)) continue;
    if (ownName != name && isSameBook(name, stem)) previous.push_back(parent + "/" + name);
  }
  dir.close();
  if (previous.empty()) return;

  // The newest saved position wins.
  std::string newest;
  uint32_t newestTime = 0;
  for (const auto& folder : previous) {
    HalFile progress;
    if (!Storage.openFileForRead("BCH", folder + "/progress.bin", progress)) continue;
    const uint32_t time = progress.modificationTime();
    progress.close();
    if (newest.empty() || time > newestTime) {
      newest = folder;
      newestTime = time;
    }
  }

  std::string keep;
  const std::string target = newCachePath + "/progress.bin";
  if (!newest.empty() && !Storage.exists(target.c_str())) {
    const std::string source = newest + "/progress.bin";
    if (Storage.rename(source.c_str(), target.c_str())) {
      LOG_DBG("BCH", "Kept reading position from %s", newest.c_str());
    } else {
      LOG_ERR("BCH", "Could not move %s, keeping that folder", source.c_str());
      keep = newest;
    }
  }

  for (const auto& folder : previous) {
    if (folder == keep) continue;
    if (!Storage.removeDir(folder.c_str())) {
      LOG_ERR("BCH", "Could not remove old cache %s", folder.c_str());
    }
  }
}

}  // namespace BookCacheHandover

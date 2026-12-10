#pragma once

#include <string>

// A book's cache folder is named after its path, size and modification time
// ("epub_<path hash>_<size>_<time>"), so a replaced or edited book gets a new
// one. When that new folder is created, the book's earlier folders (same path
// hash, including the older "epub_<path hash>" form) still hold its reading
// position and take up space. adoptPrevious() moves the newest progress.bin
// into the new folder and removes the earlier folders.
namespace BookCacheHandover {

// True if `name` is a cache folder of the book whose folders start with `stem`
// ("epub_<path hash>"): exactly `stem`, or `stem` followed by '_'.
bool isSameBook(const char* name, const std::string& stem);

// `newCachePath` must exist. Earlier folders whose progress.bin could not be
// moved are kept, so a position is never lost to a failed rename.
void adoptPrevious(const std::string& newCachePath);

}  // namespace BookCacheHandover

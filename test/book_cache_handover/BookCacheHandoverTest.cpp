#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include "BookCacheHandover.h"
#include "HalStorage.h"
#include "test/ScopedTempDir.h"

namespace fs = std::filesystem;

namespace {

class BookCacheHandoverTest : public ::testing::Test {
 protected:
  fs::path folder(const std::string& name) const { return dir_.path() / name; }

  fs::path makeFolder(const std::string& name) const {
    fs::create_directories(folder(name) / "sections");
    std::ofstream(folder(name) / "book.bin") << "index";
    return folder(name);
  }

  void writeProgress(const fs::path& cache, const std::string& bytes, int ageSeconds = 0) const {
    std::ofstream(cache / "progress.bin") << bytes;
    fs::last_write_time(cache / "progress.bin", fs::file_time_type::clock::now() - std::chrono::seconds(ageSeconds));
  }

  static std::string read(const fs::path& path) {
    std::ifstream input(path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
  }

  void SetUp() override { Storage.failRenameFrom.clear(); }

  ScopedTempDir dir_;
};

TEST(BookCacheHandoverName, MatchesOnlyTheSamePathHash) {
  EXPECT_TRUE(BookCacheHandover::isSameBook("epub_123", "epub_123"));
  EXPECT_TRUE(BookCacheHandover::isSameBook("epub_123_4000_77", "epub_123"));
  EXPECT_FALSE(BookCacheHandover::isSameBook("epub_1234_4000_77", "epub_123"));
  EXPECT_FALSE(BookCacheHandover::isSameBook("epub_12", "epub_123"));
  EXPECT_FALSE(BookCacheHandover::isSameBook("xtc_123", "epub_123"));
  EXPECT_FALSE(BookCacheHandover::isSameBook(nullptr, "epub_123"));
}

TEST_F(BookCacheHandoverTest, ReplacedBookKeepsPositionAndOldFolderGoes) {
  const fs::path old = makeFolder("epub_123_4000_77");
  writeProgress(old, "position");
  const fs::path fresh = folder("epub_123_4100_88");
  fs::create_directories(fresh);

  BookCacheHandover::adoptPrevious(fresh.string());

  EXPECT_EQ(read(fresh / "progress.bin"), "position");
  EXPECT_FALSE(fs::exists(old));
}

TEST_F(BookCacheHandoverTest, FolderFromBeforeTheSizeAndTimeKeyIsTakenOver) {
  const fs::path legacy = makeFolder("epub_123");
  writeProgress(legacy, "legacy");
  const fs::path fresh = folder("epub_123_4000_77");
  fs::create_directories(fresh);

  BookCacheHandover::adoptPrevious(fresh.string());

  EXPECT_EQ(read(fresh / "progress.bin"), "legacy");
  EXPECT_FALSE(fs::exists(legacy));
}

TEST_F(BookCacheHandoverTest, NewestPositionWinsAndAllEarlierFoldersGo) {
  const fs::path older = makeFolder("epub_123");
  writeProgress(older, "older", 3600);
  const fs::path newer = makeFolder("epub_123_4000_77");
  writeProgress(newer, "newer");
  const fs::path noProgress = makeFolder("epub_123_3900_66");
  const fs::path fresh = folder("epub_123_4100_88");
  fs::create_directories(fresh);

  BookCacheHandover::adoptPrevious(fresh.string());

  EXPECT_EQ(read(fresh / "progress.bin"), "newer");
  EXPECT_FALSE(fs::exists(older));
  EXPECT_FALSE(fs::exists(newer));
  EXPECT_FALSE(fs::exists(noProgress));
}

TEST_F(BookCacheHandoverTest, OtherBooksAndFilesAreLeftAlone) {
  const fs::path other = makeFolder("epub_1234_4000_77");
  writeProgress(other, "other book");
  const fs::path xtc = makeFolder("xtc_123");
  std::ofstream(folder("epub_123_note")) << "a file, not a folder";
  const fs::path fresh = folder("epub_123_4100_88");
  fs::create_directories(fresh);

  BookCacheHandover::adoptPrevious(fresh.string());

  EXPECT_FALSE(fs::exists(fresh / "progress.bin"));
  EXPECT_TRUE(fs::exists(other / "progress.bin"));
  EXPECT_TRUE(fs::exists(xtc));
  EXPECT_TRUE(fs::exists(folder("epub_123_note")));
}

TEST_F(BookCacheHandoverTest, ExistingPositionInTheNewFolderIsKept) {
  const fs::path old = makeFolder("epub_123_4000_77");
  writeProgress(old, "old");
  const fs::path fresh = folder("epub_123_4100_88");
  fs::create_directories(fresh);
  writeProgress(fresh, "current");

  BookCacheHandover::adoptPrevious(fresh.string());

  EXPECT_EQ(read(fresh / "progress.bin"), "current");
  EXPECT_FALSE(fs::exists(old));
}

TEST_F(BookCacheHandoverTest, FolderIsKeptWhenItsPositionCannotBeMoved) {
  const fs::path old = makeFolder("epub_123_4000_77");
  writeProgress(old, "position");
  const fs::path stale = makeFolder("epub_123");
  const fs::path fresh = folder("epub_123_4100_88");
  fs::create_directories(fresh);
  Storage.failRenameFrom = (old / "progress.bin").string();

  BookCacheHandover::adoptPrevious(fresh.string());

  EXPECT_FALSE(fs::exists(fresh / "progress.bin"));
  EXPECT_EQ(read(old / "progress.bin"), "position");
  EXPECT_FALSE(fs::exists(stale));
}

}  // namespace

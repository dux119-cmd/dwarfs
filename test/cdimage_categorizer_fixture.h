/* SPDX-License-Identifier: GPL-3.0-or-later */

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <dwarfs/command_line.h>
#include <dwarfs/writer/categorizer.h>

#include "mmap_mock.h"
#include "test_helpers.h"
#include "test_logger.h"

using namespace dwarfs;

// The samples in test/cdimage are made by test/cdimage/generate.py.
namespace cdimage_test {

inline std::filesystem::path const test_dir{
    std::filesystem::path(TEST_DATA_DIR).make_preferred()};
inline std::filesystem::path const cdimage_dir{test_dir / "cdimage"};

inline constexpr uint64_t kSector{2352};
inline constexpr uint64_t kData{32}; // sectors in data tracks
inline constexpr uint64_t kAudio{16};

using regions = std::vector<std::pair<std::string, uint64_t>>;

} // namespace cdimage_test

using cdimage_test::cdimage_dir;
using cdimage_test::regions;

class cdimage_categorizer : public ::testing::Test {
 protected:
  void SetUp() override {
    writer::categorizer_registry catreg;

    cli::options opts;
    catreg.add_options(opts);

    opts.parse({});

    catmgr = std::make_shared<writer::categorizer_manager>(lgr, cdimage_dir);
    catmgr->add(catreg.create(lgr, "cdimage", nullptr));
  }

  void TearDown() override {
    lgr.clear();
    catmgr.reset();
  }

  regions categorize(std::string const& dir, std::string const& file) {
    auto const path = cdimage_dir / dir / file;
    auto job = catmgr->job(path);
    auto const mm = test::make_real_file_view(path);
    job.set_total_size(mm.size());
    job.categorize_random_access(mm);
    auto const frags = job.result();

    EXPECT_TRUE(frags.size() == 0 || frags.total_size() == mm.size());

    regions result;
    for (auto const& f : frags) {
      result.emplace_back(catmgr->category_name(f.category().value()),
                          f.size());
    }
    return result;
  }

  std::shared_ptr<writer::categorizer_manager> catmgr;
  test::test_logger lgr{logger::INFO};
};

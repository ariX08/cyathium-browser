// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_protection_stats.h"

#include "base/files/file_path.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cyathium {
namespace {

TEST(CyathiumProtectionStatsTest, TracksCategoriesPerProfileAndSite) {
  CyathiumProtectionStats::ResetForTesting();
  const base::FilePath profile_a(FILE_PATH_LITERAL("/profile-a"));
  const base::FilePath profile_b(FILE_PATH_LITERAL("/profile-b"));

  CyathiumProtectionStats::RecordBlockedRequest(
      profile_a, false, "news.example",
      CyathiumProtectionStats::BlockCategory::kNetworkProtection);
  CyathiumProtectionStats::RecordBlockedRequest(
      profile_a, false, "news.example",
      CyathiumProtectionStats::BlockCategory::kStudyMode);
  CyathiumProtectionStats::RecordCosmeticRulesApplied(
      profile_a, false, "news.example", 3);
  CyathiumProtectionStats::RecordBlockedRequest(
      profile_b, false, "news.example",
      CyathiumProtectionStats::BlockCategory::kNetworkProtection);

  const SiteProtectionStats stats =
      CyathiumProtectionStats::GetForSite(profile_a, false, "news.example");
  EXPECT_EQ(stats.network_requests_blocked, 1);
  EXPECT_EQ(stats.study_mode_requests_blocked, 1);
  EXPECT_EQ(stats.cosmetic_rules_applied, 3);
  EXPECT_EQ(CyathiumProtectionStats::GetForSite(profile_b, false,
                                                 "news.example")
                .network_requests_blocked,
            1);
  EXPECT_EQ(CyathiumProtectionStats::GetForSite(profile_a, false,
                                                 "other.example")
                .network_requests_blocked,
            0);
}

TEST(CyathiumProtectionStatsTest, OffTheRecordIsSeparate) {
  CyathiumProtectionStats::ResetForTesting();
  const base::FilePath profile(FILE_PATH_LITERAL("/profile"));
  CyathiumProtectionStats::RecordBlockedRequest(
      profile, true, "news.example",
      CyathiumProtectionStats::BlockCategory::kStudyMode);
  EXPECT_EQ(CyathiumProtectionStats::GetForSite(profile, false, "news.example")
                .study_mode_requests_blocked,
            0);
  EXPECT_EQ(CyathiumProtectionStats::GetForSite(profile, true, "news.example")
                .study_mode_requests_blocked,
            1);
}

}  // namespace
}  // namespace cyathium

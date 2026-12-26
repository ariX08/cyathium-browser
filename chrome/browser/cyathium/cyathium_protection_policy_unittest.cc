// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_protection_policy.h"

#include <string>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

namespace cyathium {

TEST(CyathiumProtectionPolicyTest, BlocksKnownAdvertisingHosts) {
  EXPECT_TRUE(IsBlockedAdvertisingOrTrackingUrl(
      GURL("https://securepubads.doubleclick.net/pagead/ads")));
  EXPECT_TRUE(IsBlockedAdvertisingOrTrackingUrl(
      GURL("https://www.google-analytics.com/g/collect")));
}

TEST(CyathiumProtectionPolicyTest, DoesNotBlockLookalikeDomains) {
  EXPECT_FALSE(IsBlockedAdvertisingOrTrackingUrl(
      GURL("https://doubleclick.net.attacker.example/")));
  EXPECT_FALSE(IsBlockedAdvertisingOrTrackingUrl(
      GURL("https://notdoubleclick.net/")));
}

TEST(CyathiumProtectionPolicyTest, BlocksUserDefinedHostsAndSubdomains) {
  const std::vector<std::string> custom = {"ads.example"};
  EXPECT_TRUE(IsBlockedAdvertisingOrTrackingUrl(
      GURL("https://ads.example/banner.js"), custom));
  EXPECT_TRUE(IsBlockedAdvertisingOrTrackingUrl(
      GURL("https://cdn.ads.example/banner.js"), custom));
  EXPECT_FALSE(IsBlockedAdvertisingOrTrackingUrl(
      GURL("https://ads.example.attacker.test/banner.js"), custom));
}

TEST(CyathiumProtectionPolicyTest, StudyModeAllowsCuratedEducationHosts) {
  EXPECT_TRUE(IsAllowedStudyModeUrl(
      GURL("https://www.khanacademy.org/math"), {}));
  EXPECT_TRUE(IsAllowedStudyModeUrl(
      GURL("https://onlinecourses.nptel.ac.in/"), {}));
}

TEST(CyathiumProtectionPolicyTest, StudyModeBlocksAdultAndDistractionHosts) {
  EXPECT_EQ(StudyModeBlockReason::kAdultCategory,
            GetStudyModeBlockReason(GURL("https://www.xvideos.com/"), {}));
  EXPECT_EQ(StudyModeBlockReason::kDistractionCategory,
            GetStudyModeBlockReason(GURL("https://www.youtube.com/"), {}));
}

TEST(CyathiumProtectionPolicyTest, StudyModeAllowsCustomExactAndSubdomains) {
  const std::vector<std::string> allowlist = {"example.edu"};
  EXPECT_TRUE(IsAllowedStudyModeUrl(
      GURL("https://courses.example.edu/"), allowlist));
  EXPECT_FALSE(IsAllowedStudyModeUrl(
      GURL("https://example.edu.attacker.example/"), allowlist));
}

TEST(CyathiumProtectionPolicyTest, StudyModeRejectsUnknownDestinations) {
  EXPECT_FALSE(IsAllowedStudyModeUrl(GURL("https://example.com/"), {}));
}

TEST(CyathiumProtectionPolicyTest, StudyModeBlocksUnapprovedSubresourceOrigins) {
  EXPECT_FALSE(
      IsAllowedStudyModeResourceUrl(GURL("https://cdn.example.com/app.js"), {}));
  EXPECT_TRUE(
      IsAllowedStudyModeResourceUrl(GURL("https://static.khanacademy.org/app.js"), {}));
  EXPECT_TRUE(IsAllowedStudyModeResourceUrl(
      GURL("data:text/plain,lesson"), {}));
  EXPECT_TRUE(IsAllowedStudyModeResourceUrl(
      GURL("blob:https://www.khanacademy.org/1234"), {}));
}

TEST(CyathiumProtectionPolicyTest, KeepsBrowserOwnedPagesAvailable) {
  EXPECT_TRUE(IsAllowedStudyModeUrl(GURL("chrome://cyathium/"), {}));
  EXPECT_TRUE(IsAllowedStudyModeUrl(GURL("about:blank"), {}));
}

}  // namespace cyathium

// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_cosmetic_filter.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace cyathium {

TEST(CyathiumCosmeticFilterTest, AppliesExactAndSubdomainRules) {
  const auto selectors =
      CyathiumCosmeticFilterTabHelper::GetSelectorsForUrl(
          GURL("https://www.example.com/story"),
          {"example.com##.ad-slot", "cdn.example.com##.other"});
  ASSERT_EQ(selectors.size(), 1u);
  EXPECT_EQ(selectors[0], ".ad-slot");
}

TEST(CyathiumCosmeticFilterTest, AppliesNegatedAndGlobalDomains) {
  const auto selectors =
      CyathiumCosmeticFilterTabHelper::GetSelectorsForUrl(
          GURL("https://news.example/story"),
          {"*##.generic-ad", "example|~news.example##.ad", "example##.except"});
  EXPECT_EQ(selectors.size(), 2u);
}

TEST(CyathiumCosmeticFilterTest, ExceptionsRemoveMatchingSelectors) {
  const auto selectors =
      CyathiumCosmeticFilterTabHelper::GetSelectorsForUrl(
          GURL("https://shop.example/"),
          {"example##.sponsored", "shop.example#@#.sponsored",
           "example##.cookie"});
  ASSERT_EQ(selectors.size(), 1u);
  EXPECT_EQ(selectors[0], ".cookie");
}

TEST(CyathiumCosmeticFilterTest, IgnoresInvalidAndNonWebRules) {
  const auto selectors =
      CyathiumCosmeticFilterTabHelper::GetSelectorsForUrl(
          GURL("chrome://settings/"),
          {"*##.ad", "example.com##.other"});
  EXPECT_TRUE(selectors.empty());
}

}  // namespace cyathium

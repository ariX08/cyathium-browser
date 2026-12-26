// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_filter_engine.h"

#include <string>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

namespace cyathium {
namespace {

FilterDecision Evaluate(const std::vector<std::string>& rules,
                        const char* url,
                        const char* document_url,
                        const char* type) {
  CyathiumFilterEngine engine(rules);
  return engine.Evaluate(
      {GURL(url), GURL(document_url), std::string(type)});
}

TEST(CyathiumFilterEngineTest, DomainAnchoredRuleMatchesSubdomains) {
  EXPECT_TRUE(Evaluate({"||ads.example^"}, "https://cdn.ads.example/ad.js",
                       "https://news.example/", "script")
                  .block);
  EXPECT_FALSE(Evaluate({"||ads.example^"}, "https://notexample.com/ad.js",
                        "https://news.example/", "script")
                   .block);
}

TEST(CyathiumFilterEngineTest, ResourceTypeOptionsAreApplied) {
  EXPECT_TRUE(Evaluate({"||ads.example^$script,image"},
                       "https://ads.example/banner.js",
                       "https://news.example/", "script")
                  .block);
  EXPECT_FALSE(Evaluate({"||ads.example^$script"},
                        "https://ads.example/banner.png",
                        "https://news.example/", "image")
                   .block);
}

TEST(CyathiumFilterEngineTest, ThirdPartyAndDomainOptionsAreApplied) {
  EXPECT_TRUE(Evaluate({"||tracker.example^$third-party,domain=news.example"},
                       "https://tracker.example/pixel",
                       "https://news.example/article", "image")
                  .block);
  EXPECT_FALSE(Evaluate({"||tracker.example^$third-party"},
                        "https://tracker.example/pixel",
                        "https://tracker.example/", "image")
                   .block);
  EXPECT_FALSE(Evaluate({"||tracker.example^$domain=~news.example"},
                        "https://tracker.example/pixel",
                        "https://news.example/", "image")
                   .block);
}

TEST(CyathiumFilterEngineTest, ExceptionsOverrideOrdinaryRules) {
  EXPECT_FALSE(Evaluate({"||ads.example^",
                         "@@||ads.example/allow^"},
                        "https://ads.example/allow.js",
                        "https://news.example/", "script")
                   .block);
  EXPECT_TRUE(Evaluate({"||ads.example^",
                        "@@||ads.example/allow^"},
                       "https://ads.example/other.js",
                       "https://news.example/", "script")
                  .block);
}

TEST(CyathiumFilterEngineTest, ImportantRuleCannotBeOverriddenByOrdinaryException) {
  EXPECT_TRUE(Evaluate({"||ads.example^$important",
                        "@@||ads.example^"},
                       "https://ads.example/ad.js",
                       "https://news.example/", "script")
                  .block);
}

TEST(CyathiumFilterEngineTest, GenericWildcardAndAnchorsWork) {
  EXPECT_TRUE(Evaluate({"|https://news.example/ads/*|"},
                       "https://news.example/ads/banner",
                       "https://news.example/", "image")
                  .block);
  EXPECT_FALSE(Evaluate({"|https://news.example/ads/*|"},
                        "https://news.example/ads/banner?campaign=1",
                        "https://news.example/", "image")
                   .block);
}

TEST(CyathiumFilterEngineTest, UnsupportedOptionsAreReportedAndIgnored) {
  CyathiumFilterEngine engine({"||ads.example^$redirect=noopjs",
                               "||tracker.example^$third-party"});
  EXPECT_EQ(engine.supported_rule_count(), 1u);
  EXPECT_EQ(engine.unsupported_rule_count(), 1u);
  EXPECT_FALSE(engine.Evaluate({GURL("https://ads.example/ad.js"),
                               GURL("https://news.example/"), "script"})
                   .block);
  EXPECT_TRUE(engine.Evaluate({GURL("https://tracker.example/pixel"),
                               GURL("https://news.example/"), "image"})
                  .block);
}

}  // namespace
}  // namespace cyathium

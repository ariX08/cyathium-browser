// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_protection_stats.h"

#include <algorithm>
#include <string>
#include <utility>

#include "base/no_destructor.h"

namespace cyathium {
namespace {

constexpr size_t kMaximumTrackedSites = 2048;
constexpr int kMaximumCounterValue = 1000000000;

std::string ProfileKey(const base::FilePath& profile_path) {
  return profile_path.AsUTF8Unsafe();
}

}  // namespace

// static
CyathiumProtectionStats& CyathiumProtectionStats::Get() {
  static base::NoDestructor<CyathiumProtectionStats> instance;
  return *instance;
}

// static
void CyathiumProtectionStats::RecordBlockedRequest(
    const base::FilePath& profile_path,
    bool off_the_record,
    std::string_view site_host,
    BlockCategory category) {
  if (site_host.empty()) {
    return;
  }
  auto& instance = Get();
  base::AutoLock lock(instance.lock_);
  Key key(ProfileKey(profile_path), off_the_record, std::string(site_host));
  if (!instance.stats_.contains(key) &&
      instance.stats_.size() >= kMaximumTrackedSites) {
    return;
  }

  SiteProtectionStats& site_stats = instance.stats_[std::move(key)];
  int& counter = category == BlockCategory::kStudyMode
                     ? site_stats.study_mode_requests_blocked
                     : site_stats.network_requests_blocked;
  counter = std::min(counter + 1, kMaximumCounterValue);
}

// static
void CyathiumProtectionStats::RecordCosmeticRulesApplied(
    const base::FilePath& profile_path,
    bool off_the_record,
    std::string_view site_host,
    size_t rule_count) {
  if (site_host.empty() || rule_count == 0) {
    return;
  }
  auto& instance = Get();
  base::AutoLock lock(instance.lock_);
  Key key(ProfileKey(profile_path), off_the_record, std::string(site_host));
  if (!instance.stats_.contains(key) &&
      instance.stats_.size() >= kMaximumTrackedSites) {
    return;
  }

  SiteProtectionStats& site_stats = instance.stats_[std::move(key)];
  const int increment = static_cast<int>(
      std::min(rule_count, static_cast<size_t>(kMaximumCounterValue)));
  site_stats.cosmetic_rules_applied =
      std::min(site_stats.cosmetic_rules_applied + increment,
               kMaximumCounterValue);
}

// static
SiteProtectionStats CyathiumProtectionStats::GetForSite(
    const base::FilePath& profile_path,
    bool off_the_record,
    std::string_view site_host) {
  auto& instance = Get();
  base::AutoLock lock(instance.lock_);
  const Key key(ProfileKey(profile_path), off_the_record,
                std::string(site_host));
  const auto it = instance.stats_.find(key);
  return it == instance.stats_.end() ? SiteProtectionStats() : it->second;
}

// static
void CyathiumProtectionStats::ResetForTesting() {
  auto& instance = Get();
  base::AutoLock lock(instance.lock_);
  instance.stats_.clear();
}

}  // namespace cyathium

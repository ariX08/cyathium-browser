// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_PROTECTION_STATS_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_PROTECTION_STATS_H_

#include <stddef.h>

#include <map>
#include <string>
#include <string_view>
#include <tuple>

#include "base/files/file_path.h"
#include "base/synchronization/lock.h"

namespace cyathium {

struct SiteProtectionStats {
  int network_requests_blocked = 0;
  int study_mode_requests_blocked = 0;
  int cosmetic_rules_applied = 0;
};

// Volatile, profile-scoped and hostname-only counters. No full URLs, query
// strings, request paths or browsing history are retained.
class CyathiumProtectionStats final {
 public:
  enum class BlockCategory {
    kNetworkProtection,
    kStudyMode,
  };

  static void RecordBlockedRequest(const base::FilePath& profile_path,
                                   bool off_the_record,
                                   std::string_view site_host,
                                   BlockCategory category);
  static void RecordCosmeticRulesApplied(const base::FilePath& profile_path,
                                         bool off_the_record,
                                         std::string_view site_host,
                                         size_t rule_count);
  static SiteProtectionStats GetForSite(const base::FilePath& profile_path,
                                        bool off_the_record,
                                        std::string_view site_host);
  static void ResetForTesting();

 private:
  using Key = std::tuple<std::string, bool, std::string>;

  static CyathiumProtectionStats& Get();

  mutable base::Lock lock_;
  std::map<Key, SiteProtectionStats> stats_ GUARDED_BY(lock_);
};

}  // namespace cyathium

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_PROTECTION_STATS_H_

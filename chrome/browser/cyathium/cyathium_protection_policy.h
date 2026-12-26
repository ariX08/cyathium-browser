// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_PROTECTION_POLICY_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_PROTECTION_POLICY_H_

#include <string>
#include <vector>

#include "url/gurl.h"

namespace cyathium {

enum class StudyModeBlockReason {
  kNone,
  kAdultCategory,
  kDistractionCategory,
  kNotOnAllowlist,
  kUnsupportedScheme,
};

bool IsBlockedAdvertisingOrTrackingUrl(const GURL& url);
bool IsAllowedStudyModeUrl(
    const GURL& url,
    const std::vector<std::string>& custom_allowed_hosts);
StudyModeBlockReason GetStudyModeBlockReason(
    const GURL& url,
    const std::vector<std::string>& custom_allowed_hosts);
bool IsHostOrSubdomainOf(const std::string& host,
                         const std::string& allowed_host);

}  // namespace cyathium

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_PROTECTION_POLICY_H_

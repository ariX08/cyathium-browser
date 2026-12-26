// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_navigation_throttle.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "chrome/browser/cyathium/cyathium_prefs.h"
#include "chrome/browser/cyathium/cyathium_protection_policy.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle_registry.h"

namespace cyathium {

// static
void CyathiumNavigationThrottle::MaybeCreateAndAdd(
    content::NavigationThrottleRegistry& registry,
    Profile* profile) {
  if (!profile->GetPrefs()->GetBoolean(prefs::kStudyModeEnabled)) {
    return;
  }

  std::vector<std::string> custom_allowed_hosts;
  for (const auto& value :
       profile->GetPrefs()->GetList(prefs::kStudyModeAllowedHosts)) {
    if (value.is_string()) {
      custom_allowed_hosts.push_back(value.GetString());
    }
  }

  registry.AddThrottle(std::make_unique<CyathiumNavigationThrottle>(
      registry, std::move(custom_allowed_hosts)));
}

CyathiumNavigationThrottle::CyathiumNavigationThrottle(
    content::NavigationThrottleRegistry& registry,
    std::vector<std::string> custom_allowed_hosts)
    : content::NavigationThrottle(registry),
      custom_allowed_hosts_(std::move(custom_allowed_hosts)) {}

CyathiumNavigationThrottle::~CyathiumNavigationThrottle() = default;

content::NavigationThrottle::ThrottleCheckResult
CyathiumNavigationThrottle::CheckCurrentDestination(bool can_block_request) {
  if (IsAllowedStudyModeUrl(navigation_handle()->GetURL(),
                            custom_allowed_hosts_)) {
    return PROCEED;
  }
  return can_block_request ? BLOCK_REQUEST : CANCEL_AND_IGNORE;
}

content::NavigationThrottle::ThrottleCheckResult
CyathiumNavigationThrottle::WillStartRequest() {
  return CheckCurrentDestination(/*can_block_request=*/true);
}

content::NavigationThrottle::ThrottleCheckResult
CyathiumNavigationThrottle::WillRedirectRequest() {
  return CheckCurrentDestination(/*can_block_request=*/true);
}

content::NavigationThrottle::ThrottleCheckResult
CyathiumNavigationThrottle::WillCommitWithoutUrlLoader() {
  return CheckCurrentDestination(/*can_block_request=*/false);
}

const char* CyathiumNavigationThrottle::GetNameForLogging() {
  return "CyathiumNavigationThrottle";
}

}  // namespace cyathium

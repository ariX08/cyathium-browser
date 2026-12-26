// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_navigation_throttle.h"

#include "chrome/browser/cyathium/cyathium_protection_stats.h"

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
#include "content/public/browser/web_contents.h"
#include "net/base/net_errors.h"
#include "url/gurl.h"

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
      registry, std::move(custom_allowed_hosts), profile->GetPath(),
      profile->IsOffTheRecord()));
}

CyathiumNavigationThrottle::CyathiumNavigationThrottle(
    content::NavigationThrottleRegistry& registry,
    std::vector<std::string> custom_allowed_hosts,
    base::FilePath profile_path,
    bool off_the_record)
    : content::NavigationThrottle(registry),
      custom_allowed_hosts_(std::move(custom_allowed_hosts)),
      profile_path_(std::move(profile_path)),
      off_the_record_(off_the_record) {}

CyathiumNavigationThrottle::~CyathiumNavigationThrottle() = default;

content::NavigationThrottle::ThrottleCheckResult
CyathiumNavigationThrottle::CheckCurrentDestination(bool can_block_request) {
  const GURL& url = navigation_handle()->GetURL();
  if (IsAllowedStudyModeUrl(url, custom_allowed_hosts_)) {
    return PROCEED;
  }
  const GURL& committed_url =
      navigation_handle()->GetWebContents()->GetLastCommittedURL();
  const std::string site_host =
      committed_url.SchemeIsHTTPOrHTTPS() ? committed_url.host() : url.host();
  CyathiumProtectionStats::RecordBlockedRequest(
      profile_path_, off_the_record_, site_host,
      CyathiumProtectionStats::BlockCategory::kStudyMode);
  if (!can_block_request) {
    return CANCEL_AND_IGNORE;
  }

  std::string reason = "This destination is not on your approved learning list.";
  switch (GetStudyModeBlockReason(url, custom_allowed_hosts_)) {
    case StudyModeBlockReason::kAdultCategory:
      reason = "This destination is in a blocked adult-content category.";
      break;
    case StudyModeBlockReason::kDistractionCategory:
      reason = "This destination is in a blocked distraction category.";
      break;
    case StudyModeBlockReason::kUnsupportedScheme:
      reason = "This destination type is not available in Study Mode.";
      break;
    case StudyModeBlockReason::kNotOnAllowlist:
      break;
    case StudyModeBlockReason::kNone:
      return PROCEED;
  }

  std::string error_page =
      "<!doctype html><html lang='en'><meta charset='utf-8'>"
      "<meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>Blocked by Cyathium Study Mode</title>"
      "<style>body{margin:0;background:#f3f6f8;color:#17212c;"
      "font:16px/1.5 system-ui,sans-serif;display:grid;min-height:100vh;"
      "place-items:center}.card{max-width:560px;margin:24px;padding:36px;"
      "background:white;border:1px solid #dfe6eb;border-radius:20px}"
      "h1{font-size:28px;letter-spacing:-.04em;margin:0 0 12px}"
      "p{color:#5e6d78}a{color:#315d7c;font-weight:650}</style>"
      "<main class='card'><p>CYATHIUM · STUDY MODE</p>"
      "<h1>Stay on your learning path.</h1><p>";
  error_page += reason;
  error_page +=
      "</p><p>To change your approved learning sites, open "
      "<a href='cyathium://protection'>Cyathium Control Center</a>.</p></main>"
      "</html>";
  return {BLOCK_REQUEST, net::ERR_BLOCKED_BY_CLIENT, std::move(error_page)};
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

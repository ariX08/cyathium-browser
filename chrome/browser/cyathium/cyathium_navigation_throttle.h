// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_NAVIGATION_THROTTLE_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_NAVIGATION_THROTTLE_H_

#include <string>

#include "base/files/file_path.h"
#include <vector>

#include "chrome/browser/cyathium/cyathium_protection_stats.h"
#include "content/public/browser/navigation_throttle.h"

class Profile;

namespace content {
class NavigationThrottleRegistry;
}

namespace cyathium {

class CyathiumNavigationThrottle final
    : public content::NavigationThrottle {
 public:
  static void MaybeCreateAndAdd(
      content::NavigationThrottleRegistry& registry,
      Profile* profile);

  CyathiumNavigationThrottle(
      content::NavigationThrottleRegistry& registry,
      std::vector<std::string> custom_allowed_hosts,
      base::FilePath profile_path,
      bool off_the_record);
  ~CyathiumNavigationThrottle() override;

  CyathiumNavigationThrottle(const CyathiumNavigationThrottle&) = delete;
  CyathiumNavigationThrottle& operator=(const CyathiumNavigationThrottle&) =
      delete;

  ThrottleCheckResult WillStartRequest() override;
  ThrottleCheckResult WillRedirectRequest() override;
  ThrottleCheckResult WillCommitWithoutUrlLoader() override;
  const char* GetNameForLogging() override;

 private:
  ThrottleCheckResult CheckCurrentDestination(bool can_block_request);

  const std::vector<std::string> custom_allowed_hosts_;
  const base::FilePath profile_path_;
  const bool off_the_record_;
};

}  // namespace cyathium

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_NAVIGATION_THROTTLE_H_

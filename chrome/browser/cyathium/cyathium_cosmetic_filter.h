// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_COSMETIC_FILTER_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_COSMETIC_FILTER_H_

#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"
#include "url/gurl.h"

class Profile;

namespace content {
class NavigationHandle;
class WebContents;
class RenderFrameHost;
}

namespace cyathium {

// Applies only declarative CSS element-hiding rules in a browser-created
// isolated world. Procedural filters and scriptlets are deliberately excluded.
class CyathiumCosmeticFilterTabHelper final
    : public content::WebContentsObserver,
      public content::WebContentsUserData<CyathiumCosmeticFilterTabHelper> {
 public:
  ~CyathiumCosmeticFilterTabHelper() override;

  static void MaybeCreateForWebContents(content::WebContents* web_contents,
                                        Profile* profile);

  static std::vector<std::string> GetSelectorsForUrl(
      const GURL& url,
      const std::vector<std::string>& rules);

 private:
  friend class content::WebContentsUserData<CyathiumCosmeticFilterTabHelper>;
  CyathiumCosmeticFilterTabHelper(content::WebContents* web_contents,
                                  Profile* profile);

  void DidFinishNavigation(content::NavigationHandle* navigation_handle)
      override;
  void ApplyRules(content::RenderFrameHost* render_frame_host,
                  const GURL& document_url);

  const raw_ptr<Profile> profile_;
  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

}  // namespace cyathium

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_COSMETIC_FILTER_H_

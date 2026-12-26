// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_URL_LOADER_THROTTLE_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_URL_LOADER_THROTTLE_H_

#include <memory>
#include <string>
#include <vector>

#include "chrome/browser/cyathium/cyathium_filter_engine.h"
#include "net/url_request/redirect_info.h"
#include "services/network/public/mojom/url_loader.mojom.h"
#include "third_party/blink/public/common/loader/url_loader_throttle.h"
#include "url/gurl.h"

namespace network {
struct ResourceRequest;
}

namespace cyathium {

class CyathiumURLLoaderThrottle final : public blink::URLLoaderThrottle {
 public:
  CyathiumURLLoaderThrottle(bool ad_blocking_enabled,
                            bool study_mode_enabled,
                            bool is_document_request,
                            std::vector<std::string> custom_allowed_hosts,
                            std::vector<std::string> custom_blocked_hosts,
                            std::vector<std::string> disabled_ad_blocking_hosts,
                            std::shared_ptr<const CyathiumFilterEngine> filter_engine,
                            GURL top_frame_url,
                            std::string resource_type);
  ~CyathiumURLLoaderThrottle() override;

  CyathiumURLLoaderThrottle(const CyathiumURLLoaderThrottle&) = delete;
  CyathiumURLLoaderThrottle& operator=(const CyathiumURLLoaderThrottle&) =
      delete;

  void WillStartRequest(network::ResourceRequest* request,
                        bool* /*defer*/) override;
  void WillRedirectRequest(
      net::RedirectInfo* redirect_info,
      const network::mojom::URLResponseHead& /*response_head*/,
      bool* /*defer*/,
      network::HttpRequestHeadersUpdateParams* /*headers_update_params*/)
      override;

 private:
  bool ShouldBlockUrl(const GURL& url) const;
  void CancelRequest();

  const bool ad_blocking_enabled_;
  const bool study_mode_enabled_;
  const bool is_document_request_;
  const std::vector<std::string> custom_allowed_hosts_;
  const std::vector<std::string> custom_blocked_hosts_;
  const std::vector<std::string> disabled_ad_blocking_hosts_;
  const std::shared_ptr<const CyathiumFilterEngine> filter_engine_;
  const GURL top_frame_url_;
  const std::string resource_type_;
  GURL document_url_;
  bool cancellation_requested_ = false;
};

}  // namespace cyathium

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_URL_LOADER_THROTTLE_H_

// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_url_loader_throttle.h"

#include <utility>

#include "chrome/browser/cyathium/cyathium_protection_policy.h"
#include "net/base/net_errors.h"
#include "net/url_request/redirect_info.h"
#include "services/network/public/cpp/resource_request.h"

namespace cyathium {

CyathiumURLLoaderThrottle::CyathiumURLLoaderThrottle(
    bool ad_blocking_enabled,
    bool study_mode_enabled,
    bool is_document_request,
    std::vector<std::string> custom_allowed_hosts,
    std::vector<std::string> custom_blocked_hosts)
    : ad_blocking_enabled_(ad_blocking_enabled),
      study_mode_enabled_(study_mode_enabled),
      is_document_request_(is_document_request),
      custom_allowed_hosts_(std::move(custom_allowed_hosts)),
      custom_blocked_hosts_(std::move(custom_blocked_hosts)) {}

CyathiumURLLoaderThrottle::~CyathiumURLLoaderThrottle() = default;

bool CyathiumURLLoaderThrottle::ShouldBlockUrl(const GURL& url) const {
  if (study_mode_enabled_) {
    const bool allowed = is_document_request_
                             ? IsAllowedStudyModeUrl(url, custom_allowed_hosts_)
                             : IsAllowedStudyModeResourceUrl(
                                   url, custom_allowed_hosts_);
    if (!allowed) {
      return true;
    }
  }
  return ad_blocking_enabled_ &&
         IsBlockedAdvertisingOrTrackingUrl(url, custom_blocked_hosts_);
}

void CyathiumURLLoaderThrottle::CancelRequest() {
  if (cancellation_requested_) {
    return;
  }
  cancellation_requested_ = true;
  if (delegate_) {
    delegate_->CancelWithError(net::ERR_BLOCKED_BY_CLIENT,
                               "Blocked by Cyathium protection policy");
  }
}

void CyathiumURLLoaderThrottle::WillStartRequest(
    network::ResourceRequest* request,
    bool* /*defer*/) {
  if (request && ShouldBlockUrl(request->url)) {
    CancelRequest();
  }
}

void CyathiumURLLoaderThrottle::WillRedirectRequest(
    net::RedirectInfo* redirect_info,
    const network::mojom::URLResponseHead& /*response_head*/,
    bool* /*defer*/,
    network::HttpRequestHeadersUpdateParams* /*headers_update_params*/) {
  if (redirect_info && ShouldBlockUrl(redirect_info->new_url)) {
    CancelRequest();
  }
}

}  // namespace cyathium

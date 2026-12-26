// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_cosmetic_filter.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/json/json_writer.h"
#include "base/values.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/cyathium/cyathium_prefs.h"
#include "chrome/browser/cyathium/cyathium_filter_engine_manager.h"
#include "chrome/browser/cyathium/cyathium_protection_policy.h"
#include "chrome/browser/cyathium/cyathium_protection_stats.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/common/isolated_world_ids.h"
#include "url/gurl.h"

namespace cyathium {
namespace {

constexpr size_t kMaximumCosmeticRules = 5000;
constexpr size_t kMaximumSelectorLength = 512;
constexpr int32_t kCyathiumCosmeticWorldId =
    content::ISOLATED_WORLD_ID_CONTENT_END + 1;

bool DomainExpressionMatches(std::string_view expression,
                             std::string_view host) {
  if (expression.empty()) {
    return true;
  }

  bool has_positive_domain = false;
  bool positive_match = false;
  for (std::string domain :
       base::SplitString(expression, "|", base::TRIM_WHITESPACE,
                         base::SPLIT_WANT_NONEMPTY)) {
    bool excluded = false;
    if (!domain.empty() && domain.front() == '~') {
      excluded = true;
      domain.erase(domain.begin());
    } else {
      has_positive_domain = true;
    }
    if (base::StartsWith(domain, "*.")) {
      domain.erase(0, 2);
    }
    const bool matches =
        domain == "*" || IsHostOrSubdomainOf(std::string(host), domain);
    if (matches && excluded) {
      return false;
    }
    if (matches && !excluded) {
      positive_match = true;
    }
  }
  return !has_positive_domain || positive_match;
}

struct ParsedCosmeticRule {
  std::string selector;
  bool exception = false;
  bool applies = false;
};

ParsedCosmeticRule ParseCosmeticRule(std::string_view line,
                                     const GURL& url) {
  ParsedCosmeticRule result;
  if (!url.SchemeIsHTTPOrHTTPS() || line.empty() ||
      line.size() > kMaximumSelectorLength + 1024 || line.front() == '!') {
    return result;
  }

  size_t marker = line.find("##");
  size_t marker_size = 2;
  const size_t exception_marker = line.find("#@#");
  if (exception_marker != std::string_view::npos &&
      (marker == std::string_view::npos || exception_marker < marker)) {
    marker = exception_marker;
    marker_size = 3;
    result.exception = true;
  }
  if (marker == std::string_view::npos) {
    return result;
  }

  const std::string_view domain_expression = line.substr(0, marker);
  std::string selector = base::TrimWhitespaceASCII(
      line.substr(marker + marker_size), base::TRIM_WHITESPACE);
  if (selector.empty() || selector.size() > kMaximumSelectorLength ||
      selector.find_first_of("{}\r\n") != std::string::npos) {
    return result;
  }

  result.applies = DomainExpressionMatches(domain_expression, url.host());
  result.selector = std::move(selector);
  return result;
}

}  // namespace

WEB_CONTENTS_USER_DATA_KEY_IMPL(CyathiumCosmeticFilterTabHelper);

CyathiumCosmeticFilterTabHelper::CyathiumCosmeticFilterTabHelper(
    content::WebContents* web_contents,
    Profile* profile)
    : content::WebContentsObserver(web_contents),
      content::WebContentsUserData<CyathiumCosmeticFilterTabHelper>(
          *web_contents),
      profile_(profile) {}

CyathiumCosmeticFilterTabHelper::~CyathiumCosmeticFilterTabHelper() = default;

void CyathiumCosmeticFilterTabHelper::MaybeCreateForWebContents(
    content::WebContents* web_contents,
    Profile* profile) {
  if (!web_contents || !profile ||
      !profile->GetPrefs()->GetBoolean(prefs::kAdBlockingEnabled) ||
      (profile->GetPrefs()->GetList(prefs::kCustomCosmeticRules).empty() &&
       CyathiumFilterEngineManager::GetSignedCosmeticRules().empty())) {
    return;
  }
  CreateForWebContents(web_contents, profile);
}

std::vector<std::string>
CyathiumCosmeticFilterTabHelper::GetSelectorsForUrl(
    const GURL& url,
    const std::vector<std::string>& rules) {
  std::vector<std::string> selectors;
  std::vector<std::string> exceptions;
  const size_t count = std::min(rules.size(), kMaximumCosmeticRules);
  for (size_t i = 0; i < count; ++i) {
    ParsedCosmeticRule rule = ParseCosmeticRule(rules[i], url);
    if (!rule.applies) {
      continue;
    }
    std::vector<std::string>& destination =
        rule.exception ? exceptions : selectors;
    if (std::ranges::find(destination, rule.selector) == destination.end()) {
      destination.push_back(std::move(rule.selector));
    }
  }

  std::erase_if(selectors, [&](const std::string& selector) {
    return std::ranges::find(exceptions, selector) != exceptions.end();
  });
  return selectors;
}

void CyathiumCosmeticFilterTabHelper::DidFinishNavigation(
    content::NavigationHandle* navigation_handle) {
  if (!profile_->GetPrefs()->GetBoolean(prefs::kAdBlockingEnabled) ||
      !navigation_handle->HasCommitted() || navigation_handle->IsErrorPage() ||
      navigation_handle->IsSameDocument()) {
    return;
  }
  ApplyRules(navigation_handle->GetRenderFrameHost(),
             navigation_handle->GetURL());
}

void CyathiumCosmeticFilterTabHelper::ApplyRules(
    content::RenderFrameHost* render_frame_host,
    const GURL& document_url) {
  if (!render_frame_host || !document_url.SchemeIsHTTPOrHTTPS()) {
    return;
  }
  const GURL& top_level_url = web_contents()->GetLastCommittedURL();
  const std::string& protection_host =
      top_level_url.SchemeIsHTTPOrHTTPS() ? top_level_url.host()
                                         : document_url.host();
  for (const auto& value :
       profile_->GetPrefs()->GetList(prefs::kDisabledAdBlockingHosts)) {
    if (value.is_string() &&
        IsHostOrSubdomainOf(protection_host, value.GetString())) {
      return;
    }
  }

  std::vector<std::string> rules =
      CyathiumFilterEngineManager::GetSignedCosmeticRules();
  for (const auto& value :
       profile_->GetPrefs()->GetList(prefs::kCustomCosmeticRules)) {
    if (value.is_string()) {
      rules.push_back(value.GetString());
    }
  }
  std::vector<std::string> selectors = GetSelectorsForUrl(document_url, rules);
  if (selectors.empty()) {
    return;
  }
  CyathiumProtectionStats::RecordCosmeticRulesApplied(
      profile_->GetPath(), profile_->IsOffTheRecord(), protection_host,
      selectors.size());

  base::Value::List selector_values;
  for (const std::string& selector : selectors) {
    selector_values.Append(selector);
  }
  std::string selectors_json;
  if (!base::JSONWriter::Write(selector_values, &selectors_json)) {
    return;
  }

  std::string script =
      "(()=>{const selectors=" + selectors_json +
      R"(;let style=document.querySelector('style[data-cyathium-cosmetic]');
if(!style){style=document.createElement('style');style.dataset.cyathiumCosmetic='true';}
const rules=[];
for(const selector of selectors){try{if(CSS.supports('selector('+selector+')'))rules.push(selector+'{display:none!important}');}catch(e){}}
style.textContent=rules.join('\n');
if(style.textContent&&!style.isConnected)(document.head||document.documentElement).appendChild(style);
})();)";
  render_frame_host->ExecuteJavaScriptInIsolatedWorld(
      base::UTF8ToUTF16(script),
      base::BindOnce([](base::Value) {}),
      kCyathiumCosmeticWorldId);
}

}  // namespace cyathium

// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/cyathium/cyathium_ui.h"

#include <memory>
#include <string>
#include <vector>

#include "base/strings/join.h"
#include "base/strings/string_util.h"
#include "chrome/browser/cyathium/cyathium_prefs.h"
#include "chrome/browser/cyathium/cyathium_protection_stats.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/webui/cyathium/cyathium_handler.h"
#include "chrome/grit/cyathium_resources.h"
#include "chrome/grit/cyathium_resources_map.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/common/url_constants.h"
#include "ui/webui/webui_util.h"

namespace cyathium {

CyathiumUIConfig::CyathiumUIConfig()
    : DefaultWebUIConfig(content::kChromeUIScheme, "cyathium") {}

}  // namespace cyathium

CyathiumUI::CyathiumUI(content::WebUI* web_ui)
    : content::WebUIController(web_ui) {
  Profile* profile = Profile::FromWebUI(web_ui);
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      web_ui->GetWebContents()->GetBrowserContext(), "cyathium");

  webui::SetupWebUIDataSource(source, kCyathiumResources,
                              IDR_CYATHIUM_INDEX_HTML);

  const auto* prefs = profile->GetPrefs();
  source->AddBoolean("adBlockingEnabled",
                     prefs->GetBoolean(cyathium::prefs::kAdBlockingEnabled));
  source->AddBoolean("studyModeEnabled",
                     prefs->GetBoolean(cyathium::prefs::kStudyModeEnabled));

  const std::string query =
      web_ui->GetWebContents()->GetLastCommittedURL().query();
  std::string site_host;
  if (base::StartsWith(query, "site=")) {
    site_host = query.substr(5);
  }
  const GURL canonical_site("https://" + site_host + "/");
  if (!site_host.empty() &&
      (!canonical_site.is_valid() || canonical_site.host() != site_host ||
       canonical_site.path_piece() != "/")) {
    site_host.clear();
  }
  bool site_protection_enabled = !site_host.empty();
  if (!site_host.empty()) {
    for (const auto& value :
         prefs->GetList(cyathium::prefs::kDisabledAdBlockingHosts)) {
      if (value.is_string() && value.GetString() == site_host) {
        site_protection_enabled = false;
        break;
      }
    }
  }
  source->AddString("siteHost", site_host);
  source->AddBoolean("hasSiteContext", !site_host.empty());
  source->AddBoolean("siteProtectionEnabled", site_protection_enabled);
  const cyathium::SiteProtectionStats site_stats =
      cyathium::CyathiumProtectionStats::GetForSite(
          profile->GetPath(), profile->IsOffTheRecord(), site_host);
  source->AddInteger("siteNetworkBlocked",
                     site_stats.network_requests_blocked);
  source->AddInteger("siteStudyModeBlocked",
                     site_stats.study_mode_requests_blocked);
  source->AddInteger("siteCosmeticRulesApplied",
                     site_stats.cosmetic_rules_applied);

  std::vector<std::string> allowed_hosts;
  for (const auto& value :
       prefs->GetList(cyathium::prefs::kStudyModeAllowedHosts)) {
    if (value.is_string()) {
      allowed_hosts.push_back(value.GetString());
    }
  }
  source->AddString("studyModeHosts", base::JoinString(allowed_hosts, "\n"));

  std::vector<std::string> blocked_hosts;
  for (const auto& value :
       prefs->GetList(cyathium::prefs::kCustomBlockedHosts)) {
    if (value.is_string()) {
      blocked_hosts.push_back(value.GetString());
    }
  }
  source->AddString("customBlockedHosts",
                    base::JoinString(blocked_hosts, "\n"));

  std::vector<std::string> custom_filter_rules;
  for (const auto& value :
       prefs->GetList(cyathium::prefs::kCustomFilterRules)) {
    if (value.is_string()) {
      custom_filter_rules.push_back(value.GetString());
    }
  }
  source->AddString("customFilterRules",
                    base::JoinString(custom_filter_rules, "\n"));

  std::vector<std::string> custom_cosmetic_rules;
  for (const auto& value :
       prefs->GetList(cyathium::prefs::kCustomCosmeticRules)) {
    if (value.is_string()) {
      custom_cosmetic_rules.push_back(value.GetString());
    }
  }
  source->AddString("customCosmeticRules",
                    base::JoinString(custom_cosmetic_rules, "\n"));

  web_ui->AddMessageHandler(std::make_unique<cyathium::CyathiumHandler>(profile));
}

CyathiumUI::~CyathiumUI() = default;

// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/cyathium/cyathium_ui.h"

#include <memory>
#include <string>
#include <vector>

#include "base/strings/join.h"
#include "chrome/browser/cyathium/cyathium_prefs.h"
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

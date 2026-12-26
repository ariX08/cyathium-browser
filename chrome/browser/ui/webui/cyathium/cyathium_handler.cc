// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/cyathium/cyathium_handler.h"

#include <algorithm>
#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "chrome/browser/cyathium/cyathium_prefs.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "url/gurl.h"

namespace cyathium {

CyathiumHandler::CyathiumHandler(Profile* profile) : profile_(profile) {}
CyathiumHandler::~CyathiumHandler() = default;

void CyathiumHandler::RegisterMessages() {
  web_ui()->RegisterMessageCallback(
      "setAdBlockingEnabled",
      base::BindRepeating(&CyathiumHandler::HandleSetAdBlocking,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "setStudyModeEnabled",
      base::BindRepeating(&CyathiumHandler::HandleSetStudyMode,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "addStudyModeHost",
      base::BindRepeating(&CyathiumHandler::HandleAddAllowedHost,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "removeStudyModeHost",
      base::BindRepeating(&CyathiumHandler::HandleRemoveAllowedHost,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "addBlockedHost",
      base::BindRepeating(&CyathiumHandler::HandleAddBlockedHost,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "removeBlockedHost",
      base::BindRepeating(&CyathiumHandler::HandleRemoveBlockedHost,
                          base::Unretained(this)));
}

void CyathiumHandler::HandleSetAdBlocking(const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_bool()) {
    return;
  }
  profile_->GetPrefs()->SetBoolean(prefs::kAdBlockingEnabled,
                                   args[0].GetBool());
}

void CyathiumHandler::HandleSetStudyMode(const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_bool()) {
    return;
  }
  profile_->GetPrefs()->SetBoolean(prefs::kStudyModeEnabled,
                                   args[0].GetBool());
}

void CyathiumHandler::HandleAddAllowedHost(const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_string()) {
    return;
  }

  std::string host =
      base::ToLowerASCII(base::TrimWhitespaceASCII(args[0].GetString(),
                                                    base::TRIM_WHITESPACE));
  if (host.empty() || host.find_first_of("/:@?#\\") != std::string::npos ||
      host.find(' ') != std::string::npos || host.find('*') != std::string::npos) {
    return;
  }

  const GURL parsed("https://" + host + "/");
  if (!parsed.is_valid() || parsed.host() != host ||
      parsed.path_piece() != "/" || parsed.has_query() || parsed.has_ref()) {
    return;
  }

  base::Value::List updated =
      profile_->GetPrefs()->GetList(prefs::kStudyModeAllowedHosts).Clone();
  const bool exists = std::ranges::any_of(updated, [&host](const base::Value& v) {
    return v.is_string() && v.GetString() == host;
  });
  if (!exists) {
    updated.Append(host);
    profile_->GetPrefs()->SetList(prefs::kStudyModeAllowedHosts,
                                  std::move(updated));
  }
}

void CyathiumHandler::HandleRemoveAllowedHost(const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_string()) {
    return;
  }
  const std::string host = args[0].GetString();
  base::Value::List updated;
  for (const auto& value :
       profile_->GetPrefs()->GetList(prefs::kStudyModeAllowedHosts)) {
    if (!value.is_string() || value.GetString() != host) {
      updated.Append(value.Clone());
    }
  }
  profile_->GetPrefs()->SetList(prefs::kStudyModeAllowedHosts,
                                std::move(updated));
}

void CyathiumHandler::HandleAddBlockedHost(const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_string()) {
    return;
  }

  std::string host =
      base::ToLowerASCII(base::TrimWhitespaceASCII(args[0].GetString(),
                                                    base::TRIM_WHITESPACE));
  if (host.empty() || host.find_first_of("/: @?#\\") != std::string::npos ||
      host.find(' ') != std::string::npos || host.find('*') != std::string::npos) {
    return;
  }

  const GURL parsed("https://" + host + "/");
  if (!parsed.is_valid() || parsed.host() != host ||
      parsed.path_piece() != "/" || parsed.has_query() || parsed.has_ref()) {
    return;
  }

  base::Value::List updated =
      profile_->GetPrefs()->GetList(prefs::kCustomBlockedHosts).Clone();
  const bool exists = std::ranges::any_of(updated, [&host](const base::Value& v) {
    return v.is_string() && v.GetString() == host;
  });
  if (!exists) {
    updated.Append(host);
    profile_->GetPrefs()->SetList(prefs::kCustomBlockedHosts,
                                  std::move(updated));
  }
}

void CyathiumHandler::HandleRemoveBlockedHost(const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_string()) {
    return;
  }
  const std::string host = args[0].GetString();
  base::Value::List updated;
  for (const auto& value :
       profile_->GetPrefs()->GetList(prefs::kCustomBlockedHosts)) {
    if (!value.is_string() || value.GetString() != host) {
      updated.Append(value.Clone());
    }
  }
  profile_->GetPrefs()->SetList(prefs::kCustomBlockedHosts,
                                std::move(updated));
}

}  // namespace cyathium

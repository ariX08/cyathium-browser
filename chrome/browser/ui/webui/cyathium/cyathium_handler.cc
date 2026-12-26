// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/cyathium/cyathium_handler.h"

#include <algorithm>
#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "base/strings/string_split.h"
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
  web_ui()->RegisterMessageCallback(
      "setCustomFilterRules",
      base::BindRepeating(&CyathiumHandler::HandleSetCustomFilterRules,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "setCustomCosmeticRules",
      base::BindRepeating(&CyathiumHandler::HandleSetCustomCosmeticRules,
                          base::Unretained(this)));
  web_ui()->RegisterMessageCallback(
      "setSiteProtection",
      base::BindRepeating(&CyathiumHandler::HandleSetSiteProtection,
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

void CyathiumHandler::HandleSetCustomFilterRules(
    const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_string()) {
    return;
  }
  const std::string& text = args[0].GetString();
  if (text.size() > 256 * 1024) {
    return;
  }

  base::Value::List updated;
  size_t line_count = 0;
  for (const std::string& line :
       base::SplitString(text, "\n", base::TRIM_WHITESPACE,
                         base::SPLIT_WANT_NONEMPTY)) {
    if (++line_count > 5000 || line.size() > 4096) {
      return;
    }
    if (line.front() == '!' || base::StartsWith(line, "[")) {
      continue;
    }
    updated.Append(line);
  }
  profile_->GetPrefs()->SetList(prefs::kCustomFilterRules,
                                std::move(updated));
}

void CyathiumHandler::HandleSetCustomCosmeticRules(
    const base::Value::List& args) {
  if (args.size() != 1 || !args[0].is_string()) {
    return;
  }
  const std::string& text = args[0].GetString();
  if (text.size() > 256 * 1024) {
    return;
  }

  base::Value::List updated;
  size_t line_count = 0;
  for (const std::string& line :
       base::SplitString(text, "\n", base::TRIM_WHITESPACE,
                         base::SPLIT_WANT_NONEMPTY)) {
    if (++line_count > 5000 || line.size() > 1536) {
      return;
    }
    if (line.front() == '!' || base::StartsWith(line, "[")) {
      continue;
    }
    updated.Append(line);
  }
  profile_->GetPrefs()->SetList(prefs::kCustomCosmeticRules,
                                std::move(updated));
}

void CyathiumHandler::HandleSetSiteProtection(
    const base::Value::List& args) {
  if (args.size() != 2 || !args[0].is_string() || !args[1].is_bool()) {
    return;
  }

  const std::string host =
      base::ToLowerASCII(base::TrimWhitespaceASCII(args[0].GetString(),
                                                    base::TRIM_WHITESPACE));
  if (host.empty() || host.find_first_of("/:@?#\\\\") != std::string::npos ||
      host.find(' ') != std::string::npos) {
    return;
  }
  const GURL parsed("https://" + host + "/");
  if (!parsed.is_valid() || parsed.host() != host ||
      parsed.path_piece() != "/" || parsed.has_query() || parsed.has_ref()) {
    return;
  }

  const bool enabled = args[1].GetBool();
  base::Value::List updated =
      profile_->GetPrefs()->GetList(prefs::kDisabledAdBlockingHosts).Clone();
  const bool exists = std::ranges::any_of(updated, [&host](const base::Value& v) {
    return v.is_string() && v.GetString() == host;
  });
  if (enabled && exists) {
    base::Value::List filtered;
    for (const auto& value : updated) {
      if (!value.is_string() || value.GetString() != host) {
        filtered.Append(value.Clone());
      }
    }
    updated = std::move(filtered);
  } else if (!enabled && !exists) {
    updated.Append(host);
  }
  profile_->GetPrefs()->SetList(prefs::kDisabledAdBlockingHosts,
                                std::move(updated));
}

}  // namespace cyathium

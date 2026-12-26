// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CYATHIUM_CYATHIUM_HANDLER_H_
#define CHROME_BROWSER_UI_WEBUI_CYATHIUM_CYATHIUM_HANDLER_H_

#include "base/memory/raw_ptr.h"
#include "content/public/browser/web_ui_message_handler.h"

class Profile;

namespace cyathium {

class CyathiumHandler final : public content::WebUIMessageHandler {
 public:
  explicit CyathiumHandler(Profile* profile);
  CyathiumHandler(const CyathiumHandler&) = delete;
  CyathiumHandler& operator=(const CyathiumHandler&) = delete;
  ~CyathiumHandler() override;

 private:
  void RegisterMessages() override;
  void HandleSetAdBlocking(const base::Value::List& args);
  void HandleSetStudyMode(const base::Value::List& args);
  void HandleAddAllowedHost(const base::Value::List& args);
  void HandleRemoveAllowedHost(const base::Value::List& args);
  void HandleAddBlockedHost(const base::Value::List& args);
  void HandleRemoveBlockedHost(const base::Value::List& args);
  void HandleSetCustomFilterRules(const base::Value::List& args);
  void HandleSetCustomCosmeticRules(const base::Value::List& args);
  void HandleSetSiteProtection(const base::Value::List& args);

  raw_ptr<Profile> profile_;
};

}  // namespace cyathium

#endif  // CHROME_BROWSER_UI_WEBUI_CYATHIUM_CYATHIUM_HANDLER_H_

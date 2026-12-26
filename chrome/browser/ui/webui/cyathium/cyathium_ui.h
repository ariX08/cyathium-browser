// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CYATHIUM_CYATHIUM_UI_H_
#define CHROME_BROWSER_UI_WEBUI_CYATHIUM_CYATHIUM_UI_H_

#include "content/public/browser/webui_config.h"
#include "content/public/browser/web_ui_controller.h"

class CyathiumUI;

namespace cyathium {

class CyathiumUIConfig : public content::DefaultWebUIConfig<CyathiumUI> {
 public:
  CyathiumUIConfig();
};

}  // namespace cyathium

class CyathiumUI : public content::WebUIController {
 public:
  explicit CyathiumUI(content::WebUI* web_ui);

  CyathiumUI(const CyathiumUI&) = delete;
  CyathiumUI& operator=(const CyathiumUI&) = delete;

  ~CyathiumUI() override;
};

#endif  // CHROME_BROWSER_UI_WEBUI_CYATHIUM_CYATHIUM_UI_H_

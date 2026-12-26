// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/toolbar/cyathium_toolbar_button.h"

#include "base/functional/bind.h"
#include "chrome/browser/cyathium/cyathium_prefs.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/events/event.h"
#include "url/gurl.h"

CyathiumToolbarButton::CyathiumToolbarButton(
    BrowserWindowInterface* browser,
    Type type)
    : ToolbarButton(base::BindRepeating(&CyathiumToolbarButton::OnPressed,
                                        base::Unretained(this))),
      browser_(browser),
      type_(type) {
  if (type_ == Type::kStudyMode) {
    pref_change_registrar_.Init(browser_->GetProfile()->GetPrefs());
    pref_change_registrar_.Add(
        cyathium::prefs::kStudyModeEnabled,
        base::BindRepeating(&CyathiumToolbarButton::UpdateStudyModeState,
                            base::Unretained(this)));
    UpdateStudyModeState();
  } else {
    SetText(u"Protect");
    SetTooltipText(u"Open Cyathium protection controls");
  }
}

CyathiumToolbarButton::~CyathiumToolbarButton() = default;

void CyathiumToolbarButton::OnPressed(const ui::Event& /*event*/) {
  if (!browser_ || browser_->IsDeleteScheduled()) {
    return;
  }

  if (type_ == Type::kProtection) {
    GURL protection_url("cyathium://protection");
    if (content::WebContents* contents =
            browser_->GetTabStripModel()->GetActiveWebContents()) {
      const GURL& page_url = contents->GetLastCommittedURL();
      if (page_url.SchemeIsHTTPOrHTTPS()) {
        protection_url = GURL("cyathium://protection?site=" + page_url.host());
      }
    }
    browser_->OpenGURL(
        protection_url,
        ui::mojom::WindowOpenDisposition::kNewForegroundTab);
    return;
  }

  PrefService* prefs = browser_->GetProfile()->GetPrefs();
  prefs->SetBoolean(cyathium::prefs::kStudyModeEnabled,
                    !prefs->GetBoolean(cyathium::prefs::kStudyModeEnabled));
}

void CyathiumToolbarButton::UpdateStudyModeState() {
  const bool enabled =
      browser_->GetProfile()->GetPrefs()->GetBoolean(
          cyathium::prefs::kStudyModeEnabled);
  SetText(enabled ? u"Study ON" : u"Study OFF");
  SetTooltipText(enabled ? u"Turn Study Mode off"
                         : u"Turn Study Mode on");
}


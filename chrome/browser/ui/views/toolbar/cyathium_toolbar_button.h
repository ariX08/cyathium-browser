// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TOOLBAR_CYATHIUM_TOOLBAR_BUTTON_H_
#define CHROME_BROWSER_UI_VIEWS_TOOLBAR_CYATHIUM_TOOLBAR_BUTTON_H_

#include "base/memory/raw_ptr.h"
#include "chrome/browser/ui/views/toolbar/toolbar_button.h"
#include "components/prefs/pref_change_registrar.h"

class BrowserWindowInterface;

namespace ui {
class Event;
}  // namespace ui

class CyathiumToolbarButton final : public ToolbarButton {
 public:
  enum class Type {
    kProtection,
    kStudyMode,
  };

  CyathiumToolbarButton(BrowserWindowInterface* browser, Type type);
  CyathiumToolbarButton(const CyathiumToolbarButton&) = delete;
  CyathiumToolbarButton& operator=(const CyathiumToolbarButton&) = delete;
  ~CyathiumToolbarButton() override;

 private:
  void OnPressed(const ui::Event& event);
  void UpdateStudyModeState();

  const raw_ptr<BrowserWindowInterface> browser_;
  const Type type_;
  PrefChangeRegistrar pref_change_registrar_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_TOOLBAR_CYATHIUM_TOOLBAR_BUTTON_H_

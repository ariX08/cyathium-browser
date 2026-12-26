// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_FILTER_ENGINE_MANAGER_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_FILTER_ENGINE_MANAGER_H_

#include <memory>
#include <string>
#include <vector>

#include "base/supports_user_data.h"
#include "components/prefs/pref_change_registrar.h"

class Profile;

namespace cyathium {

class CyathiumFilterEngine;

// Owns one compiled ruleset per profile. In-flight throttles retain a shared
// snapshot while preference changes atomically publish a replacement.
class CyathiumFilterEngineManager final : public base::SupportsUserData::Data {
 public:
  static CyathiumFilterEngineManager* GetForProfile(Profile* profile);

  CyathiumFilterEngineManager(const CyathiumFilterEngineManager&) = delete;
  CyathiumFilterEngineManager& operator=(const CyathiumFilterEngineManager&) =
      delete;
  ~CyathiumFilterEngineManager() override;

  std::shared_ptr<const CyathiumFilterEngine> GetEngine() const;

  static void SetSignedFilterRules(std::vector<std::string> network_rules,
                                   std::vector<std::string> cosmetic_rules);
  static std::vector<std::string> GetSignedCosmeticRules();

 private:
  explicit CyathiumFilterEngineManager(Profile* profile);
  void Rebuild();

  Profile* const profile_;
  PrefChangeRegistrar pref_change_registrar_;
  std::shared_ptr<const CyathiumFilterEngine> engine_;
};

}  // namespace cyathium

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_FILTER_ENGINE_MANAGER_H_

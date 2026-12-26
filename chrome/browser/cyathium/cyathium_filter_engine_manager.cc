// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_filter_engine_manager.h"

#include <memory>
#include <string>
#include <vector>

#include "base/check.h"
#include "base/functional/bind.h"
#include "chrome/browser/cyathium/cyathium_filter_engine.h"
#include "chrome/browser/cyathium/cyathium_prefs.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "components/prefs/pref_service.h"

namespace cyathium {
namespace {

int g_filter_engine_manager_user_data_key = 0;
std::vector<std::string> g_signed_network_rules;
std::vector<std::string> g_signed_cosmetic_rules;

}  // namespace

// static
CyathiumFilterEngineManager* CyathiumFilterEngineManager::GetForProfile(
    Profile* profile) {
  CHECK(profile);
  auto* manager = static_cast<CyathiumFilterEngineManager*>(
      profile->GetUserData(&g_filter_engine_manager_user_data_key));
  if (!manager) {
    auto owned_manager = std::unique_ptr<CyathiumFilterEngineManager>(
        new CyathiumFilterEngineManager(profile));
    manager = owned_manager.get();
    profile->SetUserData(&g_filter_engine_manager_user_data_key,
                         std::move(owned_manager));
  }
  return manager;
}

CyathiumFilterEngineManager::CyathiumFilterEngineManager(Profile* profile)
    : profile_(profile) {
  pref_change_registrar_.Init(profile_->GetPrefs());
  pref_change_registrar_.Add(
      prefs::kCustomFilterRules,
      base::BindRepeating(&CyathiumFilterEngineManager::Rebuild,
                          base::Unretained(this)));
  Rebuild();
}

CyathiumFilterEngineManager::~CyathiumFilterEngineManager() = default;

void CyathiumFilterEngineManager::Rebuild() {
  std::vector<std::string> rules = g_signed_network_rules;
  for (const auto& value :
       profile_->GetPrefs()->GetList(prefs::kCustomFilterRules)) {
    if (value.is_string()) {
      rules.push_back(value.GetString());
    }
  }
  engine_ = std::make_shared<CyathiumFilterEngine>(rules);
}

std::shared_ptr<const CyathiumFilterEngine>
CyathiumFilterEngineManager::GetEngine() const {
  return engine_;
}

// static
void CyathiumFilterEngineManager::SetSignedFilterRules(
    std::vector<std::string> network_rules,
    std::vector<std::string> cosmetic_rules) {
  g_signed_network_rules = std::move(network_rules);
  g_signed_cosmetic_rules = std::move(cosmetic_rules);

  if (!g_browser_process || !g_browser_process->profile_manager()) {
    return;
  }
  for (Profile* profile :
       g_browser_process->profile_manager()->GetLoadedProfiles()) {
    auto* manager = static_cast<CyathiumFilterEngineManager*>(
        profile->GetUserData(&g_filter_engine_manager_user_data_key));
    if (manager) {
      manager->Rebuild();
    }
  }
}

// static
std::vector<std::string>
CyathiumFilterEngineManager::GetSignedCosmeticRules() {
  return g_signed_cosmetic_rules;
}

}  // namespace cyathium

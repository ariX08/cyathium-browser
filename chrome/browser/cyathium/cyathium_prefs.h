// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_PREFS_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_PREFS_H_

namespace cyathium::prefs {

inline constexpr char kAdBlockingEnabled[] = "cyathium.ad_blocking.enabled";
inline constexpr char kStudyModeEnabled[] = "cyathium.study_mode.enabled";
inline constexpr char kStudyModeAllowedHosts[] =
    "cyathium.study_mode.allowed_hosts";
inline constexpr char kCustomBlockedHosts[] =
    "cyathium.ad_blocking.custom_blocked_hosts";
inline constexpr char kCustomFilterRules[] =
    "cyathium.ad_blocking.custom_filter_rules";
inline constexpr char kCustomCosmeticRules[] =
    "cyathium.ad_blocking.custom_cosmetic_rules";
inline constexpr char kDisabledAdBlockingHosts[] =
    "cyathium.ad_blocking.disabled_hosts";

}  // namespace cyathium::prefs

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_PREFS_H_

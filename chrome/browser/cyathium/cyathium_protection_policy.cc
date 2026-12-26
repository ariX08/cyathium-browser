// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_protection_policy.h"

#include <array>
#include <string_view>

#include "base/strings/string_util.h"

namespace cyathium {
namespace {

constexpr auto kAdvertisingAndTrackingHosts = std::to_array<std::string_view>({
    "doubleclick.net",
    "googlesyndication.com",
    "googleadservices.com",
    "adservice.google.com",
    "adnxs.com",
    "amazon-adsystem.com",
    "criteo.com",
    "taboola.com",
    "outbrain.com",
    "scorecardresearch.com",
    "quantserve.com",
    "google-analytics.com",
    "hotjar.com",
    "segment.io",
    "mixpanel.com",
});

constexpr auto kAdultCategoryHosts = std::to_array<std::string_view>({
    "pornhub.com",
    "xvideos.com",
    "xnxx.com",
    "redtube.com",
    "youporn.com",
    "onlyfans.com",
});

constexpr auto kDistractionCategoryHosts = std::to_array<std::string_view>({
    "youtube.com",
    "youtu.be",
    "instagram.com",
    "tiktok.com",
    "facebook.com",
    "x.com",
    "twitter.com",
    "reddit.com",
    "twitch.tv",
    "kick.com",
    "discord.com",
    "roblox.com",
    "steampowered.com",
    "epicgames.com",
    "netflix.com",
    "primevideo.com",
    "hotstar.com",
    "spotify.com",
    "snapchat.com",
    "pinterest.com",
});

constexpr auto kEducationHosts = std::to_array<std::string_view>({
    "ncert.nic.in",
    "diksha.gov.in",
    "swayam.gov.in",
    "swayamprabha.gov.in",
    "nptel.ac.in",
    "ndl.iitkgp.ac.in",
    "khanacademy.org",
    "coursera.org",
    "edx.org",
    "openstax.org",
    "ocw.mit.edu",
});

template <size_t N>
bool MatchesHostList(const std::string& host,
                     const std::array<std::string_view, N>& domains) {
  for (std::string_view domain : domains) {
    if (IsHostOrSubdomainOf(host, std::string(domain))) {
      return true;
    }
  }
  return false;
}

bool IsBrowserOwnedScheme(const GURL& url) {
  return url.SchemeIs("chrome") || url.SchemeIs("chrome-untrusted") ||
         url.SchemeIs("about") || url.SchemeIs("devtools");
}

bool IsAllowedEducationHost(
    const std::string& host,
    const std::vector<std::string>& custom_allowed_hosts) {
  if (MatchesHostList(host, kEducationHosts)) {
    return true;
  }
  for (const std::string& allowed_host : custom_allowed_hosts) {
    std::string normalized = base::ToLowerASCII(allowed_host);
    if (base::StartsWith(normalized, "*.")) {
      normalized.erase(0, 2);
    }
    if (!normalized.empty() && IsHostOrSubdomainOf(host, normalized)) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool IsHostOrSubdomainOf(const std::string& host,
                         const std::string& allowed_host) {
  if (host == allowed_host) {
    return true;
  }
  if (host.size() <= allowed_host.size()) {
    return false;
  }
  const size_t suffix_offset = host.size() - allowed_host.size();
  return host.compare(suffix_offset, allowed_host.size(), allowed_host) == 0 &&
         host[suffix_offset - 1] == '.';
}

bool IsBlockedAdvertisingOrTrackingUrl(
    const GURL& url,
    const std::vector<std::string>& custom_blocked_hosts) {
  if (!url.is_valid() || !url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  if (MatchesHostList(url.host(), kAdvertisingAndTrackingHosts)) {
    return true;
  }
  for (const std::string& blocked_host : custom_blocked_hosts) {
    const std::string normalized = base::ToLowerASCII(blocked_host);
    if (!normalized.empty() && IsHostOrSubdomainOf(url.host(), normalized)) {
      return true;
    }
  }
  return false;
}

StudyModeBlockReason GetStudyModeBlockReason(
    const GURL& url,
    const std::vector<std::string>& custom_allowed_hosts) {
  if (!url.is_valid()) {
    return StudyModeBlockReason::kUnsupportedScheme;
  }
  if (IsBrowserOwnedScheme(url)) {
    return StudyModeBlockReason::kNone;
  }
  if (!url.SchemeIsHTTPOrHTTPS()) {
    return StudyModeBlockReason::kUnsupportedScheme;
  }

  const std::string host = url.host();
  if (MatchesHostList(host, kAdultCategoryHosts)) {
    return StudyModeBlockReason::kAdultCategory;
  }
  if (MatchesHostList(host, kDistractionCategoryHosts)) {
    return StudyModeBlockReason::kDistractionCategory;
  }
  if (IsAllowedEducationHost(host, custom_allowed_hosts)) {
    return StudyModeBlockReason::kNone;
  }
  return StudyModeBlockReason::kNotOnAllowlist;
}

bool IsAllowedStudyModeUrl(
    const GURL& url,
    const std::vector<std::string>& custom_allowed_hosts) {
  return GetStudyModeBlockReason(url, custom_allowed_hosts) ==
         StudyModeBlockReason::kNone;
}

bool IsAllowedStudyModeResourceUrl(
    const GURL& url,
    const std::vector<std::string>& custom_allowed_hosts) {
  if (!url.is_valid()) {
    return false;
  }
  if (IsBrowserOwnedScheme(url) || url.SchemeIs("data") ||
      url.SchemeIs("blob") || url.SchemeIs("filesystem")) {
    return true;
  }
  if (!url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  const std::string host = url.host();
  return IsAllowedEducationHost(host, custom_allowed_hosts);
}

}  // namespace cyathium

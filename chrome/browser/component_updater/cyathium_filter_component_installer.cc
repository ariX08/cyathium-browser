// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/component_updater/cyathium_filter_component_installer.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/logging.h"
#include "base/memory/ref_counted.h"
#include "base/strings/string_split.h"
#include "base/task/thread_pool.h"
#include "base/values.h"
#include "base/version.h"
#include "chrome/browser/component_updater/cyathium_filter_component_public_key_hash.h"
#include "chrome/browser/cyathium/cyathium_filter_engine.h"
#include "chrome/browser/cyathium/cyathium_filter_engine_manager.h"
#include "components/component_updater/component_updater_service.h"

namespace component_updater {
namespace {

constexpr int kCyathiumFilterFormatVersion = 1;
constexpr char kManifestFormatKey[] = "cyathium_filter_format";
constexpr base::FilePath::CharType kNetworkRulesFile[] =
    FILE_PATH_LITERAL("network_filters.txt");
constexpr base::FilePath::CharType kCosmeticRulesFile[] =
    FILE_PATH_LITERAL("cosmetic_filters.txt");
constexpr size_t kMaximumFeedBytes = 2 * 1024 * 1024;
constexpr size_t kMaximumRuleCount = 5000;
constexpr size_t kMaximumNetworkRuleLength = 4096;
constexpr size_t kMaximumCosmeticRuleLength = 1536;

struct FilterData {
  std::vector<std::string> network_rules;
  std::vector<std::string> cosmetic_rules;
};

std::optional<std::vector<std::string>> ReadRuleFile(
    const base::FilePath& path,
    size_t max_line_length,
    bool cosmetic) {
  int64_t file_size = 0;
  if (!base::PathExists(path)) {
    return cosmetic ? std::optional<std::vector<std::string>>(
                          std::vector<std::string>())
                    : std::nullopt;
  }
  if (!base::GetFileSize(path, &file_size) || file_size < 0 ||
      static_cast<uint64_t>(file_size) > kMaximumFeedBytes) {
    return std::nullopt;
  }

  std::string content;
  if (!base::ReadFileToString(path, &content) ||
      content.size() > kMaximumFeedBytes) {
    return std::nullopt;
  }

  std::vector<std::string> rules;
  size_t line_count = 0;
  for (const std::string& line :
       base::SplitString(content, "\n", base::TRIM_WHITESPACE,
                         base::SPLIT_WANT_NONEMPTY)) {
    if (line.empty() || line.front() == '!' || line.front() == '[') {
      continue;
    }
    if (++line_count > kMaximumRuleCount || line.size() > max_line_length) {
      return std::nullopt;
    }
    if (cosmetic && line.find("##") == std::string::npos &&
        line.find("#@#") == std::string::npos) {
      return std::nullopt;
    }
    rules.push_back(line);
  }
  return rules;
}

std::optional<FilterData> ReadAndValidateFilterData(
    const base::FilePath& install_dir) {
  auto network_rules = ReadRuleFile(
      install_dir.Append(kNetworkRulesFile), kMaximumNetworkRuleLength,
      /*cosmetic=*/false);
  auto cosmetic_rules = ReadRuleFile(
      install_dir.Append(kCosmeticRulesFile), kMaximumCosmeticRuleLength,
      /*cosmetic=*/true);
  if (!network_rules || !cosmetic_rules || network_rules->empty()) {
    return std::nullopt;
  }

  cyathium::CyathiumFilterEngine engine(*network_rules);
  if (engine.supported_rule_count() == 0) {
    return std::nullopt;
  }

  return FilterData{std::move(*network_rules), std::move(*cosmetic_rules)};
}

void PublishFilterData(std::optional<FilterData> data) {
  if (!data) {
    LOG(ERROR) << "Cyathium rejected an invalid or unsupported filter feed.";
    return;
  }
  cyathium::CyathiumFilterEngineManager::SetSignedFilterRules(
      std::move(data->network_rules), std::move(data->cosmetic_rules));
}

}  // namespace

CyathiumFilterComponentInstallerPolicy::
    CyathiumFilterComponentInstallerPolicy() = default;
CyathiumFilterComponentInstallerPolicy::
    ~CyathiumFilterComponentInstallerPolicy() = default;

bool CyathiumFilterComponentInstallerPolicy::
    SupportsGroupPolicyEnabledComponentUpdates() const {
  return false;
}

bool CyathiumFilterComponentInstallerPolicy::RequiresNetworkEncryption()
    const {
  return true;
}

update_client::CrxInstaller::Result
CyathiumFilterComponentInstallerPolicy::OnCustomInstall(
    const base::DictValue& /*manifest*/,
    const base::FilePath& /*install_dir*/) {
  return update_client::CrxInstaller::Result(0);
}

void CyathiumFilterComponentInstallerPolicy::OnCustomUninstall() {}

bool CyathiumFilterComponentInstallerPolicy::VerifyInstallation(
    const base::DictValue& manifest,
    const base::FilePath& install_dir) const {
  const std::optional<int> format = manifest.FindInt(kManifestFormatKey);
  if (!format || *format != kCyathiumFilterFormatVersion ||
      install_dir.empty()) {
    return false;
  }
  return ReadAndValidateFilterData(install_dir).has_value();
}

void CyathiumFilterComponentInstallerPolicy::ComponentReady(
    const base::Version& version,
    const base::FilePath& install_dir,
    base::DictValue manifest) {
  const std::optional<int> format = manifest.FindInt(kManifestFormatKey);
  if (!format || *format != kCyathiumFilterFormatVersion ||
      !version.IsValid()) {
    return;
  }

  // File reads, parsing and compilation do not run on the browser UI sequence.
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::BEST_EFFORT},
      base::BindOnce(&ReadAndValidateFilterData, install_dir),
      base::BindOnce(&PublishFilterData));
}

base::FilePath
CyathiumFilterComponentInstallerPolicy::GetRelativeInstallDir() const {
  return base::FilePath(FILE_PATH_LITERAL("CyathiumFilters"));
}

void CyathiumFilterComponentInstallerPolicy::GetHash(
    std::vector<uint8_t>* hash) const {
  hash->assign(kCyathiumFilterPublicKeyHash.begin(),
               kCyathiumFilterPublicKeyHash.end());
}

std::string CyathiumFilterComponentInstallerPolicy::GetName() const {
  return "Cyathium Privacy Filter Lists";
}

update_client::InstallerAttributes
CyathiumFilterComponentInstallerPolicy::GetInstallerAttributes() const {
  return {};
}

void RegisterCyathiumFilterComponent(ComponentUpdateService* cus) {
  if (!cus || !IsCyathiumFilterSigningKeyConfigured()) {
    // Fail closed until the owner provisions a publisher key and commits only
    // its public-key hash. No unsigned or default-key feed is accepted.
    return;
  }

  auto installer = base::MakeRefCounted<ComponentInstaller>(
      std::make_unique<CyathiumFilterComponentInstallerPolicy>());
  installer->Register(cus, base::OnceClosure());
}

}  // namespace component_updater

// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_COMPONENT_UPDATER_CYATHIUM_FILTER_COMPONENT_INSTALLER_H_
#define CHROME_BROWSER_COMPONENT_UPDATER_CYATHIUM_FILTER_COMPONENT_INSTALLER_H_

#include "components/component_updater/component_installer.h"

namespace component_updater {

class ComponentUpdateService;

class CyathiumFilterComponentInstallerPolicy final
    : public ComponentInstallerPolicy {
 public:
  CyathiumFilterComponentInstallerPolicy();
  CyathiumFilterComponentInstallerPolicy(
      const CyathiumFilterComponentInstallerPolicy&) = delete;
  CyathiumFilterComponentInstallerPolicy& operator=(
      const CyathiumFilterComponentInstallerPolicy&) = delete;
  ~CyathiumFilterComponentInstallerPolicy() override;

  bool SupportsGroupPolicyEnabledComponentUpdates() const override;
  bool RequiresNetworkEncryption() const override;
  update_client::CrxInstaller::Result OnCustomInstall(
      const base::DictValue& manifest,
      const base::FilePath& install_dir) override;
  void OnCustomUninstall() override;
  bool VerifyInstallation(const base::DictValue& manifest,
                          const base::FilePath& install_dir) const override;
  void ComponentReady(const base::Version& version,
                      const base::FilePath& install_dir,
                      base::DictValue manifest) override;
  base::FilePath GetRelativeInstallDir() const override;
  void GetHash(std::vector<uint8_t>* hash) const override;
  std::string GetName() const override;
  update_client::InstallerAttributes GetInstallerAttributes() const override;
};

void RegisterCyathiumFilterComponent(ComponentUpdateService* cus);

}  // namespace component_updater

#endif  // CHROME_BROWSER_COMPONENT_UPDATER_CYATHIUM_FILTER_COMPONENT_INSTALLER_H_

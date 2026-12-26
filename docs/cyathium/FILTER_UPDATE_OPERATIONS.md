# Cyathium signed filter component

Cyathium receives filter data as a Chromium component-update package (CRX3).
The component updater validates the package signature against the compiled
SHA-256 hash of the publisher public key before calling the installer. The
installer then validates the feed files and format, and only publishes a new
compiled ruleset after validation succeeds. A rejected update leaves the
previous installed component and active in-memory ruleset unchanged.

## Package layout

Each signed component package contains:

- `manifest.json` with `version` and integer `cyathium_filter_format: 1`;
- `network_filters.txt`, a bounded ABP-compatible network rules subset;
- `cosmetic_filters.txt`, a bounded set of `domain##selector` and
  `domain#@#selector` CSS rules.

Current safety limits are 5,000 rules per file, 2 MiB per file, 4,096
characters per network rule and 1,536 characters per cosmetic rule. The
network engine reports unsupported ABP options and ignores them. It does not
execute scriptlets or treat downloaded text as JavaScript.

## Provision the publisher key

From the Chromium source root, run:

```sh
python3 tools/cyathium/generate_filter_signing_key.py
```

OpenSSL prompts for an encryption passphrase. By default the encrypted
private key is saved in the user's home directory, outside the repository.
Back up the key and passphrase offline. The script updates
`chrome/browser/component_updater/cyathium_filter_component_public_key_hash.h`
with only the SHA-256 hash of the DER SubjectPublicKeyInfo. Commit that public
header, never the private key.

The component is deliberately not registered while that header contains its
all-zero development value.

## Update service

The component uses Chromium's Omaha-compatible component updater protocol.
The service endpoint must be operated by Cyathium and must return a CRX3
package signed by the matching private key. The standard Chromium updater
supports a URL override through the
`--component-updater=url-source=https://YOUR-UPDATE-HOST/service/update2`
switch. That override affects Chromium component update checks as a whole.
Use an HTTPS endpoint and disable update pings if the deployment does not
need them.

This repository change provides the signed component client and package
validation. It does not create or host the Omaha update service, publish
signed CRX files, or provision the production key. Those release operations
must be completed before signed updates can be enabled in a distributed
browser build.

## Rollback

The Chromium component updater retains installed component versions and only
calls `ComponentReady` after package signature and installation validation.
Cyathium performs an additional file/schema/rule check before replacing the
active compiled engine. If the newly installed data fails validation, the
current active snapshot remains in use. Publishing a higher component version
with a previous known-good list is the supported rollback mechanism.

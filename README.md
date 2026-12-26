# Cyathium Browser

Cyathium is an in-development, security-first desktop browser project built on the Chromium source tree.

The project aims to combine a carefully redesigned native browser experience with built-in advertising and tracker protection, strong privacy defaults, and a strict Study Mode for approved educational destinations.

> **Development status:** planning and engineering research. The Cyathium browser UI, native ad blocker and Study Mode are not yet implemented or ready for everyday use.

## Product documentation

- [Product Requirements Document](docs/cyathium/PRODUCT_REQUIREMENTS.md)
- [Research & Development](docs/cyathium/RESEARCH_AND_DEVELOPMENT.md)
- [Documentation index](docs/cyathium/README.md)

## Project principles

- Preserve Chromium's sandbox, Site Isolation, certificate validation and security-update foundations.
- Make network-level ad and tracker blocking a native browser capability.
- Use domain- and request-context filtering as the primary blocking strategy; IP intelligence is supplemental.
- Make Study Mode default-deny for unapproved destinations, with locally stored policy and visible controls.
- Keep browsing activity local by default and avoid telemetry that uploads browsing history.
- Measure compatibility, performance and false positives before making comparative security or blocking claims.

## Source and upstream

This repository is a fork of the [upstream Chromium source](https://github.com/chromium/chromium). Chromium is a large project; follow its official [source checkout and build documentation](docs/get_the_code.md) and the platform-specific build guide rather than treating this as a conventional small application repository.

Cyathium will retain Chromium and third-party attribution and comply with the applicable licenses of all included components and filter lists.

## Security

Cyathium is not yet a released or audited browser. Do not rely on this development tree as a security boundary or for sensitive browsing. Security features must be implemented, tested and maintained before a public release.

# Cyathium Browser

Cyathium is an in-development, security-first desktop browser project built on the Chromium source tree.

The project aims to combine a carefully redesigned native browser experience with built-in advertising and tracker protection, strong privacy defaults, and a strict Study Mode for approved educational destinations.

> **Development status:** early implementation. The current development branch contains Cyathium product branding, a native protection control center reachable at `cyathium://protection`, a Cyathium-facing alias for Chromium internal pages (for example `cyathium://settings`), profile preferences, a local hostname-based request-filtering foundation, and Study Mode navigation checks. This is not yet a complete filter-list blocker or a release-ready browser; the build and tests still need to be run.

## Product documentation

- [Product Requirements Document](docs/cyathium/PRODUCT_REQUIREMENTS.md)
- [Research & Development](docs/cyathium/RESEARCH_AND_DEVELOPMENT.md)
- [Documentation index](docs/cyathium/README.md)

## Project principles

- Preserve Chromium's sandbox, Site Isolation, certificate validation and security-update foundations.
- Make network-level ad and tracker blocking a native browser capability.
- Use domain- and request-context filtering as the primary blocking strategy; IP intelligence is supplemental.
- Provide profile-local custom blocked domains and a strict Study Mode allowlist for web navigations and external subresource origins.
- Make Study Mode default-deny for unapproved destinations, with locally stored policy and visible controls.
- Keep browsing activity local by default and avoid telemetry that uploads browsing history.
- Measure compatibility, performance and false positives before making comparative security or blocking claims.

## Product-facing internal URLs

Cyathium uses its own `cyathium://` address space for browser-owned pages.
Examples include `cyathium://settings`, `cyathium://history`, and
`cyathium://protection`. These are browser-internal aliases that Chromium
rewrites to the existing trusted WebUI destinations, preserving Chromium's
WebUI trust and process model rather than creating a separate privileged
renderer scheme.

## Source and upstream

This repository is a fork of the [upstream Chromium source](https://github.com/chromium/chromium). Chromium is a large project; follow its official [source checkout and build documentation](docs/get_the_code.md) and the platform-specific build guide rather than treating this as a conventional small application repository.

Cyathium will retain Chromium and third-party attribution and comply with the applicable licenses of all included components and filter lists.

## Security

Cyathium is not yet a released or audited browser. Do not rely on this development tree as a security boundary or for sensitive browsing. Security features must be implemented, tested and maintained before a public release.

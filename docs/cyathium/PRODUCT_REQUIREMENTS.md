# Cyathium Browser — Product Requirements Document

**Document status:** Proposed product baseline  
**Revision:** 0.1  
**Date:** 26 December 2026  
**Product repository:** [ariX08/cyathium-browser](https://github.com/ariX08/cyathium-browser)  
**Engine:** Chromium  
**Initial release target:** Windows x64 desktop  
**Implementation status:** Partial foundation implemented in the associated development PR: product branding, a native protection control center exposed at `cyathium://protection`, the `cyathium://` product URL alias (including `cyathium://settings` and `cyathium://history`), profile preferences, hostname-seed request filtering and Study Mode navigation checks. Full filter-list compatibility, cosmetic filtering, comprehensive request coverage, toolbar integration, installer assets and build/test verification remain outstanding.

---

## Product-facing internal URL scheme

Cyathium's user-facing internal URLs use the `cyathium://` scheme. The
development implementation registers that scheme as a standard and secure
browser scheme and routes it through Chromium's BrowserURLHandler to existing
trusted `chrome://` WebUI controllers. This is an alias, not a new privileged
WebUI renderer scheme.

Initial routes:
- `cyathium://settings` → Chromium Settings WebUI.
- `cyathium://history` → Chromium History WebUI.
- `cyathium://protection` → Cyathium Control Center.
- `cyathium://cyathium` → Cyathium Control Center (compatibility alias).

The original Cyathium URL should remain the virtual/display URL in the
navigation entry while the browser loads the rewritten trusted destination.
This behavior must be confirmed by a desktop browser smoke test. Do not use
direct string replacements in UI links as a substitute for the native scheme
registration and URL handler.

## 1. Executive summary

Cyathium is an independent, security-first Chromium browser intended to make private, low-distraction browsing the default. It will retain Chromium's mature rendering engine and platform security architecture while adding a native advertising and tracker protection system, a strict Study Mode, a redesigned desktop browser experience, and a transparent security/privacy control center.

Cyathium is not intended to be a Chromium reskin or an extension bundle. Its differentiators must be implemented in the browser product and request pipeline:

1. Native network request filtering with filter-list compatibility and per-site policy.
2. Cosmetic filtering and page cleanup for ads that are delivered with first-party content.
3. Privacy protections that minimize tracking, referrer leakage and unnecessary third-party requests.
4. A default-deny Study Mode in which only explicitly approved educational destinations can be opened.
5. A security posture that preserves Chromium sandboxing, Site Isolation, certificate validation and timely upstream security updates.
6. A cohesive, fast, accessible browser UI with first-class controls for blocking and Study Mode.

The product objective is to outperform Brave Shields on measured ad/tracker blocking coverage, false-positive rate, performance, transparency and Study Mode enforcement. This is a research target, not a current performance claim. No “blocks every ad” or “unhackable browser” claim may be published without repeatable evidence.

## 2. Product vision and principles

### Vision

A browser where privacy protection is built into the engine, distractions are controllable by the user, and security controls are understandable rather than hidden behind technical settings.

### Product principles

- **Secure by default:** keep Chromium's security boundaries enabled; do not trade sandboxing or isolation for convenience.
- **Local-first privacy:** browsing history, filter decisions, Study Mode allowlists and statistics remain on the device by default.
- **Block before load:** decide at the request boundary wherever possible, rather than relying only on hiding rendered elements.
- **Precise over indiscriminate:** use request context and filter semantics. Avoid broad IP ranges or domain rules that break unrelated services.
- **User control with clear consequences:** provide temporary and persistent site exceptions, explain why a request was blocked, and make Study Mode state visible.
- **Upstream-aware:** track Chromium security releases and maintain a documented patch and release process.
- **Honest security communication:** describe controls and limitations. Never promise absolute security or complete ad removal.
- **Fast and quiet:** no unnecessary telemetry, background services, promotional content or visual clutter.

## 3. Goals

### P0 — first public desktop release

1. Ship a distinct Cyathium desktop identity and browser shell on Windows x64.
2. Provide native network-level ad and tracker blocking.
3. Support maintained filter lists and a controlled update mechanism.
4. Provide cosmetic filtering for page elements and placeholders that cannot be removed by network filtering alone.
5. Provide a per-site protection panel, allowlist and block-reason visibility.
6. Provide Study Mode with strict main-frame allowlisting, category-based distraction blocking and adult-domain protection.
7. Preserve Chromium security fundamentals and deliver signed, verifiable product updates.
8. Avoid sending browsing URLs, page contents or filter-decision histories to a Cyathium server by default.

### P1 — post-MVP hardening and capability

- Advanced filter syntax and user-defined rules.
- CNAME-based tracker detection where safe and technically available.
- Cookie-banner and notification annoyance filtering.
- URL tracking-parameter cleanup with per-site compatibility controls.
- More regional filter-list options.
- Managed Study Mode policies and session locks.
- Expanded security diagnostics and downloadable, privacy-scrubbed reports.
- Linux desktop support after Windows release quality is established.

### P2 — longer-term options

- Android build.
- Optional encrypted settings/allowlist sync, only after a privacy review.
- Additional profile-management and family/managed-device features.
- Advanced site-specific privacy policies and research-grade diagnostics.

## 4. Non-goals

- Building a new web rendering engine.
- Claiming that an IP address list can identify every ad server.
- Blocking every advertisement regardless of delivery method; first-party and server-integrated promotions cannot always be separated from wanted content.
- Replacing the operating system firewall, antivirus or endpoint security.
- Treating a normal user-toggleable Study Mode as a tamper-proof parental-control boundary.
- Sending browsing traffic through a Cyathium proxy.
- Collecting browsing histories or page contents for advertising, analytics or model training.
- Shipping Google Chrome proprietary branding, keys, logos or services as Cyathium assets.
- Disabling Chromium sandboxing, Site Isolation, certificate checks or browser security mitigations to improve compatibility.

## 5. Target users and primary use cases

### Privacy-conscious everyday user
Wants advertisements, trackers, pop-ups and intrusive page elements removed without installing and maintaining extensions.

### Student
Wants a one-switch study environment that blocks entertainment and adult-category websites, keeps access to approved learning resources and explains blocked navigation attempts.

### Power user
Wants custom filter lists, per-site controls, request-level explanations and the ability to troubleshoot false positives.

### Parent, teacher or device administrator
May configure an optional managed profile with an approved educational allowlist and a session lock. Managed enforcement must be clearly distinguished from a user-controlled focus toggle.

## 6. Product scope and platform assumptions

- **Initial platform:** Windows x64.
- **Browser base:** the existing Chromium source tree in this repository.
- **Build source:** Chromium's documented depot_tools checkout/build workflow. A normal Git clone is not the supported source-checkout workflow for Chromium.
- **Release channel:** use an upstream Chromium stable branch for release builds. The current repository's main branch is an upstream auto-rolling development line and must not automatically become the production release channel.
- **Profiles:** standard local browser profiles. Protection preferences and Study Mode configuration are profile-scoped unless a managed policy explicitly applies more broadly.
- **Offline behavior:** the last verified filter and Study Mode data remain active when update services are unavailable.

## 7. Functional requirements

### 7.1 Browser shell and identity

**BR-001 — Product identity**  
All product-facing identity must use the Cyathium name, product logo, product icon, application metadata, installer identity, version surfaces and user-visible strings. Chromium attribution and required third-party notices must remain intact.

**BR-002 — Native browser experience**  
The initial product must be a real Chromium desktop browser, not an Electron wrapper or a remote web application. Tabs, omnibox, navigation, downloads, bookmarks, history, profiles, permissions and settings must work as browser-native features.

**BR-003 — Navigation and tabs**  
Provide tab creation, close, restore, pin, mute, duplicate and keyboard navigation. Window and tab actions must not introduce unsafe custom lifetime behavior or weaken Chromium UI-thread safety.

**BR-004 — Home and new tab**  
Provide a fast, minimal new-tab page with search/address entry, useful shortcuts, recent items controlled by local history settings, visible protection status and a Study Mode entry point. Avoid ad slots, engagement feeds and unnecessary recommendations.

**BR-005 — Settings architecture**  
Group settings under understandable areas: Appearance, Privacy & Security, Content Blocking, Study Mode, Site Permissions, Downloads, Profiles and About Cyathium.

### 7.2 Native ad and tracker protection

**Current implementation note (development branch):** a first native URL-loader throttle is wired into Chromium and supports a small built-in hostname seed plus profile-local custom blocked hostnames. This is an early foundation only; it does not yet parse EasyList/uBlock rules, perform cosmetic filtering, expose per-request block statistics or include a signed filter-list updater.

**AD-001 — Native request evaluation**  
Every eligible web request must be evaluated using at least the request URL, initiator/top-level site, resource type, first-party/third-party relationship and current profile policy. Redirects must be re-evaluated.

**AD-002 — Network blocking**  
Block matching advertising, tracking, analytics, beacon, unwanted pop-up and known malicious destinations before the request is completed wherever the Chromium request lifecycle allows.

**AD-003 — Filter-list compatibility**  
Support a documented, tested subset of widely used Adblock Plus-compatible filter syntax, including domain anchoring, URL patterns, resource-type options, third-party options, exceptions and important redirect/upgrade rules. Unsupported syntax must be reported during compilation rather than silently ignored.

**AD-004 — Cosmetic filtering**  
Apply safe CSS-based element hiding and site-specific cosmetic rules. Any scriptlet or procedural filtering capability must run in a constrained isolated execution context, not with page-origin privileges.

**AD-005 — Rule precedence**  
Define and test precedence among built-in security policy, user rules, site exceptions and downloaded lists. Security-critical malware/phishing blocks must not be silently overridden by a generic advertising allow rule.

**AD-006 — Per-site controls**  
The site panel must show protection state, blocked request count, tracker count where measurable, cosmetic removals where measurable, and the reason/category for a representative blocked request. It must support a temporary site exception and an explicit persistent exception.

**AD-007 — Filter management**  
Users can see enabled lists, source, last successful update, version, size and update status. Lists are individually switchable where licensing and product policy permit. Custom lists must be HTTPS sources or local files and must pass validation before activation.

**AD-008 — Safe updates**  
Filter updates must be versioned, integrity-checked and authenticated. Failed or malformed updates must leave the last known-good ruleset active. Rollback and emergency disable mechanisms must exist.

**AD-009 — IP intelligence**  
Domain and URL rules are the primary ad-blocking method. IP/CIDR rules may only supplement them when an address range is verified to be dedicated to abusive infrastructure, with evidence, expiration, provenance and a fast rollback path. Shared hosting, CDN, cloud-provider or general ASN ranges must not be blocked as ad networks.

**AD-010 — First-party advertising limitation**  
The product must clearly distinguish network-blockable ads from first-party, server-integrated or sponsored content embedded in the page's own response. Cosmetic filtering may clean up some of these placements, but Cyathium must not promise that all such content can be identified safely.

### 7.3 Study Mode

**ST-001 — One-switch activation**  
A visible Study Mode toggle must be available in the browser toolbar and in settings. The current state must remain visible while browsing.

**ST-002 — Default-deny navigation**  
When Study Mode is active, top-level web navigations are denied unless the normalized destination matches the approved educational allowlist or a narrowly defined essential-service rule. Unknown destinations are blocked.

**ST-003 — Redirect enforcement**  
Every redirect hop must be checked. An approved site must not be able to redirect a user to a non-approved destination and bypass the allowlist.

**ST-004 — Destination categories**  
Provide configurable categories for social networks, entertainment video, gaming, shopping, forums, non-educational news and adult content. Category lists must be locally cached and updateable.

**ST-005 — Education allowlist**  
Ship a conservative starter allowlist that can be edited by the user. TLD-only rules such as allowing every .edu or .ac domain are insufficient. Match normalized hostnames and support exact hosts and explicit subdomain rules.

**ST-006 — Adult-category blocking**  
Use maintained adult-domain/category data, local URL classification where justified, and SafeSearch/restricted-mode settings for supported search and media providers. Unknown sites remain denied under strict allowlist mode. Do not claim that domain lists alone can detect every adult page embedded on an otherwise permitted service.

**ST-007 — Subresource policy**  
Subresources, frames, workers, WebSockets, pop-ups, downloads and background requests must follow a separate dependency policy. Permit only the minimum approved asset/service origins required for an allowed educational site. A main-frame allowlist must not become a blanket allow for all third-party requests.

**ST-008 — Block page**  
A blocked destination displays a fast, accessible local page stating that Study Mode is active and showing the category/reason without exposing the blocked URL to a remote service. The page may provide a user-controlled request/add-to-allowlist action when the profile is not managed.

**ST-009 — Session lock**  
An optional managed configuration may lock Study Mode for a defined session. The lock must use operating-system or administrator-controlled policy where available. A normal local toggle must not be marketed as tamper-proof.

**ST-010 — Fail-safe behavior**  
If category data is missing, corrupt or expired, strict mode continues to deny unknown destinations. Existing verified allowlist entries remain available. The UI must show when protection data is stale.

### 7.4 Security and privacy

**SEC-001 — Chromium security boundaries**  
Preserve and test renderer sandboxing, Site Isolation, process separation, certificate validation and applicable exploit mitigations. No Cyathium feature may disable these by default.

**SEC-002 — Secure transport**  
Use HTTPS-first behavior where compatible, display certificate errors clearly and never silently bypass certificate validation.

**SEC-003 — Safe browsing and downloads**  
Retain or replace Chromium's threat-warning functionality only with an equivalent reviewed design. Keep dangerous-download warnings and ensure that the browser does not execute downloaded files automatically.

**SEC-004 — Site permissions**  
Provide clear controls for camera, microphone, location, notifications, clipboard, USB, Bluetooth, pop-ups, background sync and other sensitive permissions. Default to ask or block according to Chromium's secure defaults.

**SEC-005 — Data minimization**  
No default server-side history, page-content, search-query or per-request telemetry. Security feed updates must not require uploading a user's browsing history.

**SEC-006 — Diagnostics**  
Local diagnostics may contain request category and engine measurements. Export must be opt-in and redact full URLs, query strings, cookies, authorization headers, local file paths and identifiers by default.

**SEC-007 — Extension boundaries**  
Support extensions only within Chromium's security model. Study Mode must define whether extensions are allowed, and managed configurations must be able to restrict extension installation and permissions.

**SEC-008 — Internal pages**  
Product-owned privileged pages must use Chromium's WebUI security patterns and strict resource allowlists. Do not expose privileged bindings to ordinary web origins.

**SEC-009 — Update security**  
Installers, binaries and security/filter manifests must be authenticated. Updates must be resistant to tampering, downgrade and partial installation.

### 7.5 Privacy and protection dashboard

**PR-001 — Protection overview**  
Show blocked ad/tracker requests, cosmetic removals, phishing/malware blocks and Study Mode blocks separately. Do not combine unlike events into a misleading single score.

**PR-002 — Explainability**  
A block event must be attributable to a named rule/list/category and must be inspectable locally. Full destination URLs should be hidden by default in the compact UI.

**PR-003 — No remote activity dashboard**  
Protection counters are calculated locally. There is no remote user ranking, advertising profile or cross-device activity feed.

## 8. UI/UX requirements

### Visual direction

Cyathium should feel like a carefully engineered desktop product: clean, compact, calm and distinctive. Use a restrained design-token system, strong typography hierarchy, precise spacing, clear focus states and subtle interaction feedback. Light mode is the default visual reference; dark mode follows the operating-system preference and can be overridden manually. Avoid excessive gradients, oversized blank hero areas, unnecessary pill controls and decorative animation that competes with page content.

### Browser chrome

- A refined tab strip with clear active/inactive states, favicon treatment and responsive tab density.
- A compact toolbar with back, forward, reload, omnibox, protection control, Study Mode toggle and profile control.
- The omnibox must communicate secure connection state and distinguish permission/security indicators from content-blocking status.
- The protection control opens a compact site panel, not a large persistent floating dashboard.
- Menus and context menus must preserve familiar browser conventions.

### Settings and dashboards

- Use browser-native Views for desktop windowing and toolbar surfaces.
- Use Chromium WebUI for complex settings and dashboards where appropriate.
- Provide a responsive privacy dashboard with clear hierarchy, concise statistics, list management and explanations.
- Motion must be short, purposeful, interruptible and respect reduced-motion preferences.
- UI must be keyboard accessible, screen-reader labelled, high-contrast compatible and localizable.

### UI acceptance

1. No dead or decorative controls.
2. All visible protection states derive from the active policy and current counters.
3. Layout remains usable at common laptop resolutions and 100–200% scaling.
4. Dark mode has deliberate contrast, not simple color inversion.
5. Browser startup and tab interaction must not wait for filter-list downloads or remote services.
6. No product UI depends on a remote JavaScript bundle to make core browser controls work.

## 9. Non-functional requirements and quality goals

- **Performance:** request matching must be on the hot path without noticeable navigation delay. Establish reference-device measurements before setting a hard overhead budget.
- **Memory:** measure ruleset memory, renderer impact and browser-process overhead separately. Prefer compiled/indexed structures over retaining all raw filter text in memory.
- **Reliability:** malformed lists, unavailable update servers and engine failures must fail closed for security policy but must not corrupt the profile or browser startup.
- **Compatibility:** maintain a documented web-compatibility exception process and track false positives.
- **Accessibility:** meet Chromium accessibility conventions and test keyboard-only use.
- **Localization:** all user-visible strings must use Chromium's localization/resource pipeline.
- **Maintainability:** keep Cyathium code in product-owned directories and minimize modifications to shared Chromium core.
- **Observability:** use local metrics and automated test fixtures. Remote diagnostics are opt-in and privacy-scrubbed.

## 10. Success metrics and release gates

Do not publish comparative claims until the benchmark corpus and versions are pinned.

| Area | Metric | Release gate |
|---|---|---|
| Ad blocking | Network ad requests blocked on a reproducible site corpus | Reported by category and compared with the pinned Brave stable build |
| Tracking | Third-party tracking requests blocked | Reported separately from advertising |
| Cosmetic filtering | Correctly hidden ad elements and layout breakage | Visual regression suite and manual review |
| False positives | Wanted requests/sites incorrectly blocked | Tracked and below a pre-agreed threshold |
| Performance | Navigation latency, CPU, memory and startup overhead | No material regression against unmodified Chromium baseline |
| Study Mode | Unauthorized top-level navigation and redirect bypasses | Zero bypasses in the defined automated test suite |
| Security | Sandbox/Site Isolation regressions and dependency vulnerabilities | No unresolved release-blocking issue |
| Privacy | Unnecessary outbound telemetry | Network audit confirms no default browsing-history upload |
| Updates | Signature, rollback and corrupted-manifest tests | All release tests pass |

### Comparative benchmark policy

Benchmark the same browser build date, machine, profile state, network and test corpus against:
- unmodified Chromium baseline;
- Cyathium;
- current Brave stable with Shields at its default and strict configurations;
- optionally another established blocker as a research reference.

Record browser versions, filter-list versions, region, cache state, test date and whether a test requires login. Publish both coverage and breakage. A higher raw blocked-request count is not automatically better if it breaks sites or blocks legitimate resources.

## 11. Risks and mitigations

| Risk | Impact | Mitigation |
|---|---|---|
| Chromium upstream churn | Rebase and security maintenance burden | Stable release branch, upstream sync cadence and patch tracking |
| Overblocking | Broken sites and lost functionality | Exceptions, per-site diagnostics, automated compatibility corpus |
| Filter-list poisoning | Malicious or incorrect rules | Signed updates, bounded parser, provenance, last-known-good rollback |
| Shared IP blocks | Large collateral outages | Domain-first rules; prohibit broad CDN/cloud ASN blocking |
| Study Mode bypass | Loss of focus-policy integrity | Redirect, subframe, worker and background-request enforcement; managed lock where required |
| Adult content on allowed platforms | Incomplete domain-only protection | SafeSearch/restricted modes, path/category data and carefully evaluated local classification |
| Excessive memory use | Slower browser | Compiled indexes, list selection, memory benchmarks |
| Security patch lag | Exposure to known vulnerabilities | Stable-channel release process and published security cadence |
| Branding changes break builds | Build/release failures | Separate branding patch set, platform CI and resource audits |

## 12. Definition of done for the product specification

This document is complete when product, engineering and security reviewers agree on:
- supported platforms and release channel;
- the filter engine selection and licensing approach;
- the Study Mode enforcement boundary;
- the update/signing model;
- the benchmark corpus and false-positive policy;
- the first implementation milestone and owners.

This document alone does not mean any feature has been implemented or tested.

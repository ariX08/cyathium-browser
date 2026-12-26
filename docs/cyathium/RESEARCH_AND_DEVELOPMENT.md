# Cyathium Browser — Research & Development

**Document status:** Technical research and proposed architecture  
**Revision:** 0.1  
**Research snapshot:** 26 December 2026  
**Repository snapshot:** ariX08/cyathium-browser, main at f123cac2e2c1eeb17a108e05f594f849f935e2f2  
**Chromium commit position:** refs/heads/main@{#1782441}  
**Initial target:** Windows x64  
**Decision rule:** prototype and measure before committing to a large Chromium integration.

---

## 1. Executive recommendation

Build Cyathium as a product layer on Chromium, keeping changes to shared Chromium internals as small and reviewable as possible.

The recommended research path is:

1. Use Chromium's existing Subresource Filter architecture as the browser/renderer integration reference and reuse its tested concepts for indexed rulesets, document-scoped filtering and renderer communication.
2. Prototype Brave's open-source adblock-rust engine behind a Cyathium-owned C++ interface. It already supports network blocking, cosmetic filtering, resource replacements, hosts syntax and uBlock Origin syntax extensions. Its repository declares MPL-2.0; review compliance before shipping it.
3. Add a Cyathium policy layer for navigation allowlisting, request-context decisions, Study Mode, privacy defaults, signed data updates and user-facing explanations.
4. Benchmark the prototype against current Brave stable and stock Chromium before choosing whether to retain the library, extend Chromium's indexed ruleset path, or implement a narrower custom matcher.
5. Use domain/URL filtering as the primary ad-blocking system. Do not create a permanent hand-maintained list of “all ad server IPs”; that is technically unreliable and can cause significant collateral blocking.

The target is not to copy Brave's UI or make an unsupported “better than Brave” claim. The target is to build a measurable product that can beat a pinned Brave build on selected, published criteria without increasing false positives or weakening browser security.

## 2. Repository reconnaissance

### 2.1 Confirmed repository state

The fork is a complete Chromium source tree, not a small wrapper project. The GitHub repository metadata reports default branch **main**, public visibility and owner-level push/admin permissions for the connected account.

The current main commit inspected for this research is:

- Commit: **f123cac2e2c1eeb17a108e05f594f849f935e2f2**
- Commit date: 26 December 2026
- Commit position: **1782441**
- Commit message is an upstream Chromium autoroll, which indicates that main is an actively rolling development line.

The source reconnaissance was performed before the implementation commits on this branch. The initial implementation that follows it now adds Cyathium product branding, a profile-local control center, a hostname-seed URL loader throttle and a Study Mode navigation throttle. These are foundational controls only: the branch does not yet contain a full EasyList/uBlock-compatible engine, cosmetic filtering, complete worker/subresource policy, toolbar controls or a verified Windows build.

### 2.2 Relevant Chromium code already present

| Area | Repository path | Research finding | Cyathium implication |
|---|---|---|---|
| Desktop UI architecture | chrome/browser/ui/README.md | Views is used across Windows, Mac, Linux and ChromeOS; WebUI hosts settings and browser UI pages. | Build the native desktop shell in Views and product settings/dashboard pages in WebUI. |
| Browser frame | chrome/browser/ui/views/frame/browser_view.h | BrowserView is a core desktop browser-window surface. | Extend existing browser surfaces instead of building an unrelated window framework. |
| Theme resources | chrome/app/theme | GRIT resource definitions supply UI assets and scaled images. | Add Cyathium assets through Chromium resource pipelines and platform-specific resource targets. |
| Product resources | chrome/app/BUILD.gn | Product strings and branded resources are wired through Chromium build configuration. | Add a distinct product branding path; do not reuse Google Chrome assets or proprietary branding. |
| Navigation policy | content/public/browser/navigation_throttle.h | NavigationThrottle can proceed, defer, cancel or block selected navigation stages. Its comments document navigation cases where it may not run, including same-document and some activation paths. | Use it for top-level policy enforcement, but do not assume it covers every request type or every navigation path. |
| Request interception | content/public/browser/url_loader_request_interceptor.h | This is a per-request navigation interceptor, called on the UI thread. | Useful for navigation-specific handling; not a complete general subresource-blocking solution by itself. |
| Request throttles | content/public/browser/url_loader_throttles.h | Content creates URL loader throttles through the browser client and has a distinct keep-alive path. | Audit ordinary requests, keepalive, workers and other loader paths instead of implementing only a main-frame hook. |
| Existing filter system | components/subresource_filter/README.md | Chromium has an indexed, memory-mapped ruleset architecture shared across browser and renderer code. | Reuse concepts and test infrastructure rather than replacing all filtering infrastructure. |
| Build documentation | docs/get_the_code.md and docs/windows_build_instructions.md | Chromium uses the depot_tools-based checkout and platform-specific build instructions. | Follow the official checkout/build workflow; do not treat a normal Git clone as the supported Chromium checkout process. |

### 2.3 Important Subresource Filter details

The current component README describes two central inputs:
- a page-level activation signal; and
- a ruleset used to match URLs.

The implementation indexes filter rules into a FlatBuffers-based format, writes the indexed ruleset to disk and loads verified, memory-mapped data. The content layer communicates activation state to renderers and filters subresources in Blink and child-frame navigations in the browser process.

This is a valuable native integration point, but the existing product use is primarily Chrome's filtering of pages that violate the Better Ads Standard, with additional Safe Browsing-related use. That is not the same product requirement as a full browser-wide ad/tracker blocker with general filter-list grammar, cosmetic rules, custom lists and per-site policy.

**R&D conclusion:** preserve the existing component's strengths and integration points, but do not assume that enabling the existing Chromium ad filter alone delivers Cyathium's target.

### 2.4 Current Cyathium implementation on the development branch

The initial implementation has now been added on the development branch after the source reconnaissance above:

- Native profile preferences control ad blocking, Study Mode, custom blocked hostnames and custom approved education hostnames.
- A Cyathium URL-loader throttle is registered from Chromium's browser client and checks requests at start and redirect. Its first matcher uses a conservative built-in hostname seed plus profile-local custom blocked hosts.
- A Cyathium navigation throttle checks Study Mode document navigations, redirects and no-loader commits.
- Study Mode is default-deny for non-approved web destinations. The URL-loader policy also checks external network subresources; inline data/blob resources and browser-owned resource schemes are treated separately.
- Blocked Study Mode document navigations receive a local HTML explanation page.
- chrome://cyathium provides local toggles, an approved education-host editor and a custom blocked-domain editor.
- Product metadata and the Cyathium vector product mark have been started.

These changes are not yet a complete filter-list blocker. The implementation still lacks an ABP/uBlock-compatible parser, cosmetic filtering, comprehensive block-reason counters, a toolbar action, signed filter/category updates, a fully curated education dependency catalogue, full installer/raster icon rebranding and an independently verified build. The small built-in domain seed cannot guarantee removal of every advertisement or detect all adult material embedded within an otherwise permitted site.

### 2.5 Cyathium internal URL alias implementation

The product-facing `cyathium://` scheme is now registered from
`ChromeContentClient::AddAdditionalSchemes()` as standard, secure, CORS-enabled
and savable, following the Brave alias approach. Chromium's
`HandleChromeAboutAndChromeSyncRewrite()` URL handler converts the branded
scheme to the existing trusted `chrome://` destination before WebUI controller
selection. The omnibox scheme classifier recognizes `cyathium` as a URL, and
`ChromeContentBrowserClient::IsHandledURL()` keeps it inside the browser.

Current aliases:
- `cyathium://settings` → `chrome://settings`
- `cyathium://history` → `chrome://history`
- `cyathium://protection` and `cyathium://cyathium` → `chrome://cyathium`

The BrowserNavigator pre-rewrite was intentionally removed. Chromium's
navigation controller preserves the original virtual URL while applying the
BrowserURLHandler rewrite to the URL loaded by the renderer. This is the
intended way to retain a Cyathium-branded address in the omnibox while
reusing Chromium's trusted WebUI process and binding model. A real runtime
test is still required to verify address-bar display, history entries, copied
URLs, typed input, bookmarks, and browser-initiated versus link-initiated
navigation.

Regression tests were added to:
- `chrome/browser/browser_about_handler_unittest.cc`
- `chrome/browser/autocomplete/chrome_autocomplete_scheme_classifier_unittest.cc`

The tests have not been executed because no Chromium build environment is
available in this session.

### 2.5 Navigation coverage caveat

NavigationThrottle is appropriate for browser-process decisions about main-frame and frame navigations. Its own API documentation explicitly notes navigation classes for which throttles may not run, including same-document navigations and certain activations such as prerendering and back-forward cache activation.

Therefore, Study Mode and ad filtering must be designed as a layered policy:
- navigation checks for top-level destinations and redirects;
- subresource decisions for network fetches;
- frame and worker lifecycle checks;
- popup, download, WebSocket and other request-path audits;
- tests for prerender, BFCache, service workers, Web Bundles and keepalive requests where applicable.

A single navigation throttle is not a complete network firewall.

## 3. Ad-blocking research

### 3.1 Why an IP-only blocker cannot deliver the requirement

The request to identify ad servers and block their IP addresses is understandable, but IP address blocking is not a suitable primary ad-blocking system.

Reasons:

1. **Shared hosting:** unrelated websites can resolve to the same CDN or proxy address.
2. **Anycast:** the same IP can be announced from many locations and serve many unrelated customers.
3. **Cloud infrastructure:** an ad company can move between cloud regions, providers and address ranges.
4. **Dynamic mapping:** DNS answers and infrastructure allocations change; a static IP snapshot goes stale.
5. **First-party ads:** the page may receive advertisements from the same host that serves wanted content.
6. **Encrypted traffic:** an IP rule cannot identify an ad path or page context inside HTTPS.
7. **False positives:** blocking a shared IP can break video, fonts, authentication, course content, APIs or entire sites.

Cloudflare's current documentation explicitly states that proxied hostnames share Cloudflare IP ranges and that those ranges form an Anycast network. This is a concrete example of why blocking an entire shared range can take legitimate applications offline.

**Decision:** do not publish or ship an unqualified static “all ad server IPs” file.

### 3.2 Recommended filtering hierarchy

| Layer | Data and matching | Role |
|---|---|---|
| 1. URL/domain rules | Filter-list hostnames, URL patterns, path patterns, initiator and request type | Primary and most precise general-purpose blocker |
| 2. Context rules | First-party/third-party, top-level site, frame, resource type and redirect context | Reduces false positives and enables site-specific policies |
| 3. DNS hostname policy | Hostname block/allow decisions before connection where supported | Additional protection and reduced unnecessary resolution/connection work |
| 4. Cosmetic filtering | CSS selectors, element hiding and reviewed procedural/scriptlet rules | Removes inline ads and empty placeholders that cannot be blocked at the network layer |
| 5. IP/CIDR intelligence | Small, evidence-backed, time-limited ranges with known dedicated abusive use | Supplemental last-resort control only |

### 3.3 Filter sources to evaluate

The first list set should be conservative and documented:

- **EasyList:** general advertising filters.
- **EasyPrivacy:** tracking and analytics protection.
- **uBlock filters:** additional privacy and content rules, subject to exact source and license review.
- **Regional lists:** selected by the user or installation locale after compatibility testing.
- **Annoyance/cookie lists:** optional, because aggressive rules can hide legitimate controls or consent UI.
- **Threat-intelligence feeds:** phishing and malware destinations must remain a separate security category from normal advertising lists.

The EasyList project repository documents EasyList, EasyPrivacy, cookie and annoyance lists, and explains the intended categories. Every source must be checked for update reliability, license/terms, attribution requirements and false-positive handling before inclusion.

Do not enable every available list by default. A larger raw list count does not automatically mean better protection; it can increase memory use, slow matching and break sites.

### 3.4 Engine options

#### Option A — Extend Chromium Subresource Filter

**Advantages**
- Already integrated with Chromium browser and renderer lifecycle.
- Indexed ruleset and memory-mapped file model.
- Existing browser/renderer communication and verification logic.
- Native test patterns and build targets already exist in the tree.

**Limitations**
- Existing activation model and product use are narrower than a full-purpose blocker.
- A general ABP/uBO-compatible parser, cosmetic filtering, per-site dynamic rules and advanced rule actions require additional work.
- Expanding a security-sensitive content pipeline needs extensive regression testing.

#### Option B — Integrate Brave adblock-rust

**Advantages**
- A maintained open-source engine used by Brave's native ad blocker.
- Network blocking, cosmetic filtering, resource replacements, hosts syntax and uBlock Origin syntax extensions are documented.
- Provides a strong compatibility baseline and an implementation that can be benchmarked rather than recreating a mature parser immediately.
- Rust offers memory-safety advantages for parser-heavy code, though FFI and lifecycle boundaries still require careful review.

**Risks and obligations**
- MPL-2.0 applies; distribution and modification obligations must be reviewed and satisfied.
- Rust toolchain and GN integration must be verified against the fork's Chromium revision.
- It is also Brave's engine, so using it alone cannot establish that Cyathium is better than Brave.
- Filter grammar and compatibility behavior must be tested against the versions of lists actually shipped.

#### Option C — Build a custom matcher

**Advantages**
- Exact control over data structures, policy and product integration.
- Could optimize for Cyathium's specific rule set and context model.

**Risks**
- Very high parser, compatibility, security and maintenance burden.
- Easy to mishandle exceptions, redirects, Unicode/IDN hosts, request types, regular expressions and rule precedence.
- Would delay meaningful product protection until a mature test corpus exists.

### 3.5 Recommended engine experiment

Run two prototypes behind one Cyathium-owned interface:

**Prototype A:** Brave adblock-rust compiled and called through a narrow C++/Rust bridge.

**Prototype B:** Chromium Subresource Filter indexing extended with a defined filter-list subset.

Evaluate:
- supported syntax and list coverage;
- network decision correctness;
- cosmetic rule coverage;
- cold and warm memory use;
- p50/p95 decision latency;
- startup and navigation impact;
- build complexity on Windows;
- update/rollback behavior;
- false positives on a repeatable site corpus;
- licence and third-party notice requirements.

Select one primary matcher. Avoid running multiple full engines serially on every request unless benchmarks prove that a multi-stage design is necessary.

### 3.6 Proposed request-decision model

The engine should receive a normalized request context containing:
- destination URL and normalized hostname;
- initiator origin;
- top-level site;
- frame/site context;
- resource type;
- first-party or third-party relationship;
- HTTP method where available;
- redirect-chain context;
- profile and Study Mode policy state.

The decision should be explicit and explainable:
- allow;
- block;
- redirect to an approved local no-op/resource replacement;
- upgrade to HTTPS when safe;
- remove known tracking parameters where policy and site compatibility allow;
- apply a documented response policy where supported.

Rule precedence must be deterministic and tested. Built-in security restrictions must not be defeated by a generic user allow rule. User exceptions should be narrow and visible.

### 3.7 Cosmetic filtering and scriptlets

Network rules cannot remove every ad. An advertisement may be embedded in first-party markup or returned from an otherwise legitimate content API.

Cosmetic filtering should:
- use CSS element hiding for ordinary selectors;
- scope rules to the correct site and frame;
- prefer declarative rules over procedural JavaScript;
- run any necessary scriptlet in an isolated, constrained world;
- avoid granting page scripts browser privileges;
- include a per-site disable switch and diagnostic explanation;
- be tested for layout damage and false-positive hiding.

### 3.8 IP intelligence policy

An IP feed may be used only when all of the following are true:
1. The address/range has credible, current evidence of dedicated abusive use.
2. It is not a general-purpose CDN, cloud, shared-hosting or shared-Anycast range.
3. The feed identifies provenance, confidence, first-seen and expiry.
4. Rules have a short validity window and automatic expiry.
5. A signed update can remove the rule quickly.
6. The entry has a corresponding regression test and appeal/false-positive process.

The product may expose a small count of active IP rules in diagnostics, but it must not claim that a finite IP list identifies all ad servers.

## 4. Study Mode research and enforcement design

### 4.1 Policy model

Study Mode should be an explicit, local policy mode, not a cosmetic browser theme.

Its main-frame rule is **default deny**:
- allow browser-internal pages needed for control and recovery;
- allow exact or explicitly wildcarded approved educational hosts;
- allow approved redirects only after checking every destination;
- block unknown and disallowed categories.

Allowing every host under an education-looking TLD is not adequate. The allowlist should contain curated domains and user-added entries with exact/subdomain semantics.

### 4.2 Enforcement layers

1. **Top-level navigation:** evaluate start and redirect destinations in browser process.
2. **Subframes:** apply destination policy independently; do not permit an approved page to embed an unapproved site freely.
3. **Subresources:** use a per-site dependency policy for scripts, styles, fonts, images, APIs and media required by approved learning sites. Do not allow all third-party requests.
4. **Workers and background activity:** apply the same policy to service workers, shared/dedicated workers, keepalive fetches and background requests.
5. **Pop-ups and external handlers:** deny pop-ups and protocol handoffs by default while Study Mode is active unless explicitly permitted.
6. **Downloads:** restrict or require user approval; never auto-open.
7. **Search and video providers:** apply supported SafeSearch/restricted-mode controls and test that redirects cannot switch to an unrestricted destination.
8. **Adult-category destinations:** use local category data and strict allowlisting. Domain lists reduce exposure but cannot classify every individual page on a mixed-use platform.

### 4.3 Allowlist data model

Each allowlist record should contain:
- canonical hostname in normalized ASCII/Punycode form;
- exact-host or explicit-subdomain matching mode;
- optional path scope only where it is stable and safe;
- category and short human-readable rationale;
- provenance (built-in, user-added or managed);
- list version and last-verified date;
- optional dependency origins with resource-type restrictions.

Do not treat a wildcard such as *.example.com as equivalent to all unrelated registrable domains. Match against the public suffix/registrable-domain model carefully and test IDN edge cases.

### 4.4 Bypass and failure cases to test

- redirect chains and meta refresh;
- pop-ups and new windows;
- iframe and nested frame navigation;
- service-worker registration and fetch;
- WebSocket and EventSource;
- fetch/XHR from approved sites to unapproved destinations;
- downloads and external protocol handlers;
- prerender and prefetch;
- BFCache restore;
- extensions and developer tools;
- alternative profiles, guest sessions and private windows;
- browser restart while a Study Mode session lock is active.

A normal user-toggleable mode is a focus aid, not a guaranteed OS-level restriction. A managed/locked mode needs administrator-controlled policy and a separate threat model.

### 4.5 Privacy model

Study Mode allowlists and category data should be stored locally. The browser must not upload which sites a student attempted to open. A blocked page can explain the category locally. Any managed device reporting must be a separately documented, opt-in or administrator-governed feature with minimal data.

## 5. Security research and design

### 5.1 Security boundary

Cyathium inherits the Chromium attack surface. The product team must preserve security controls rather than create a weaker custom browser around the renderer.

Baseline requirements:
- renderer sandbox remains enabled;
- Site Isolation and process separation remain enabled;
- certificate verification and TLS error handling remain intact;
- privileged WebUI bindings are available only to trusted internal origins;
- download and Safe Browsing warning behavior remains reviewed;
- browser-process UI and object lifetime rules are respected;
- third-party dependencies and filter feeds are treated as untrusted inputs.

### 5.2 Threat model

| Threat | Primary controls |
|---|---|
| Malicious or compromised website | Chromium sandbox, Site Isolation, timely patches, process separation |
| Malicious advertisement or tracker | Network rules, cosmetic filtering, third-party restrictions |
| Phishing and malware destination | Chromium-compatible Safe Browsing/threat protection, signed threat data, warning UI |
| Malicious filter-list update | Signature validation, parser bounds, provenance, last-known-good rollback |
| Study Mode navigation bypass | Browser-process policy checks on redirects, frames, workers and background requests |
| Data leakage | Local-first policy, no default history uploads, permission controls, network audit |
| Malicious extension | Chromium extension security model, permission warnings, managed policy controls |
| Compromised OS or local administrator | Out of scope for normal Study Mode; document as host-level compromise |

### 5.3 Feed update integrity

Use a signed, versioned manifest for filter and category data. The updater should:
- authenticate the publisher/signature;
- verify file hashes and sizes;
- reject malformed, unsupported or downgrade versions;
- build and validate the new ruleset before activation;
- activate atomically;
- retain the previous known-good data;
- support a signed emergency rollback or revocation;
- expose last-update and stale-state indicators in settings.

Do not execute downloaded list content as code. Treat filter parsing as an attack surface and fuzz it.

### 5.4 Privacy defaults

- no remote browsing-history sync by default;
- no full-URL analytics or page-content reporting;
- no ad monetization or sponsored-result injection;
- no third-party call-home for each block decision;
- local-only counters and rule explanations;
- optional diagnostics scrub full URL paths, query strings, cookies, authorization data and identifiers.

If threat intelligence requires remote checks, document provider, data sent, retention, opt-out and fallback. Prefer a privacy-preserving locally cached feed where feasible.

## 6. Browser UI and branding research

### 6.1 Correct Chromium surfaces

The repository's UI README distinguishes:
- **Views**: desktop browser UI across Windows, Mac, Linux and ChromeOS, including browser-window surfaces and controls;
- **WebUI**: settings and browser-internal pages.

Therefore:
- keep the tab strip, toolbar, omnibox, menus, bubbles and native windowing in the Views architecture;
- build the Cyathium Privacy Center, Study Mode configuration and list management as trusted WebUI pages where that is the best fit;
- use Chromium's GRIT/resource system for icons, illustrations and strings;
- use product-owned resource directories and build targets;
- keep all internal pages behind Chromium's privileged WebUI origin/binding rules.

### 6.2 Branding workstream

Rebrand the full product surface, not just the README:
- application/product name and version strings;
- product logos, favicons, installer and uninstaller identity;
- Windows executable metadata, shortcuts and file associations;
- first-run and default-browser surfaces;
- taskbar/window icons;
- browser About/version page;
- new-tab and error pages;
- settings labels and product-owned internal pages;
- update channel and release metadata.

Preserve Chromium and third-party attribution. Do not ship Google Chrome logos, proprietary artwork, API keys or branded services as if they belong to Cyathium.

### 6.3 Design system direction

- compact, content-first desktop layout;
- consistent light/dark semantic tokens;
- restrained surfaces and borders;
- strong typography and readable density;
- clear iconography with accessible names;
- short, useful transitions with reduced-motion support;
- no permanently floating desktop widgets;
- protection controls visible but not visually noisy.

A visual refresh must not regress browser accessibility, window resizing, high-DPI behavior, keyboard accelerators or native platform conventions.

## 7. Benchmark and validation plan

### 7.1 Test corpus

Create a version-controlled test corpus containing:
- ordinary content sites with advertising;
- sites with first-party and third-party analytics;
- video/media pages;
- education and productivity sites;
- sites with cookie banners and notification prompts;
- pages with common ad layouts and placeholder elements;
- synthetic local test fixtures with known requests and rule outcomes;
- Study Mode allowed, denied, redirect, iframe, worker and download cases.

Do not use only a list of URLs and raw blocked counts. Keep stable fixtures for exact expected behavior and a broader manual compatibility set for real-world diversity.

### 7.2 Competitor comparison

Pin exact browser versions and filter-list states. Run stock Chromium, Cyathium and Brave on:
- same Windows machine and OS patch level;
- clean profiles with identical cache state;
- same network and geographic region;
- same site set and test time window;
- default and strict shield settings where applicable.

Record:
- ad requests blocked;
- tracking requests blocked;
- cosmetic removals;
- wanted requests incorrectly blocked;
- failed pages and layout regressions;
- navigation latency and page completion time;
- browser and renderer memory;
- CPU impact;
- ruleset update time and memory;
- Study Mode bypass success/failure.

Report coverage and breakage together. A blocker that blocks more requests but breaks core site functionality is not automatically superior.

### 7.3 Performance targets

Set release thresholds after the first prototype baseline. Initial engineering objectives:
- rule evaluation is asynchronous only where the request pipeline permits; do not defer navigations for remote lookups;
- no network dependency is required to make a block decision;
- compiled rules should be used on the hot path;
- filter updates occur off the critical navigation path;
- measure p50/p95 match latency and whole-browser overhead;
- establish memory budgets for the default list set and optional lists;
- verify no material startup or tab-switch regression.

Brave published an optimization in January 2026 that reduced its adblock engine memory use by 75% (about 45 MB by its reported default configuration). That demonstrates that memory optimization is a meaningful product differentiator, not an afterthought. Cyathium should measure its own memory profile rather than assume the same result.

## 8. Licensing and third-party review

- Chromium source is primarily distributed under its BSD-style license, with additional third-party licenses and notices.
- Brave adblock-rust declares MPL-2.0. If integrated or modified, preserve the required notices and meet the license's source-availability obligations for covered files.
- EasyList and associated list terms/licensing must be checked at the exact source and version used.
- Each regional, security and annoyance list requires provenance, update source, licence/terms and maintenance review.
- Use a third-party inventory and automated licence scan in CI.
- Do not copy code from a GPL-licensed project into a proprietary or differently licensed component without an explicit compatibility/legal review.

This section is an engineering checklist, not a substitute for legal review.

## 9. Proposed source layout

Prefer product-owned directories and narrow integration points. The exact GN targets must be validated in a prototype.

| Proposed area | Responsibility |
|---|---|
| chrome/browser/cyathium | Browser-process product services, profile wiring and settings integration |
| chrome/browser/ui/webui/cyathium | Privacy Center, Study Mode settings and trusted browser pages |
| chrome/browser/ui/views/cyathium | Desktop-only browser surfaces and compact toolbar controls |
| components/cyathium_adblock | Engine adapter, filter policy and rule explanation model |
| components/cyathium_study_mode | Allowlist, category policy and Study Mode state |
| components/cyathium_update | Signed filter/category manifest and atomic update service |
| chrome/app/theme/cyathium | Product logos, icons and theme resources |
| chrome/test/cyathium | Browser, UI, integration and regression tests |

Do not add broad generic product files to the root of chrome/browser/ui. The Chromium UI README asks new UI features to live in specific subdirectories with appropriate ownership.

## 10. Implementation roadmap

### Phase 0 — Documentation and baseline (current milestone)
- Confirm fork, upstream commit and permissions.
- Define PRD, R&D, threat model and architecture.
- Keep the source tree unchanged outside documentation.
- Identify Windows build prerequisites and available disk/RAM capacity.
- Establish a repeatable source checkout and build environment.

### Phase 1 — Product identity and browser shell
- Add product-owned branding resources and strings.
- Rebrand application/window/about/installer surfaces.
- Build the toolbar protection entry point and Study Mode control.
- Create trusted WebUI surfaces for settings and protection details.
- Build and smoke-test the unmodified browser behavior after branding.

### Phase 2 — Ad-block engine spike
- Build the Brave adblock-rust FFI prototype.
- Build a second prototype on the existing Subresource Filter ruleset architecture.
- Parse a conservative EasyList/EasyPrivacy test subset.
- Add deterministic request fixtures, parser fuzzing and benchmark instrumentation.
- Choose one primary matcher based on results and licence review.

### Phase 3 — Native ad and privacy protection
- Integrate the selected engine into browser request policy.
- Cover main-frame redirects, subresources, frames and worker/background paths.
- Add cosmetic filtering and per-site exceptions.
- Add signed filter updates, diagnostics and rollback.
- Run site compatibility and performance testing.

### Phase 4 — Study Mode
- Implement strict navigation allowlist and redirect checks.
- Add adult/distraction categories and local education allowlist.
- Define subresource dependency policy.
- Cover frames, workers, pop-ups, downloads and external handlers.
- Add block page, visible state, session lock policy and bypass regression tests.

### Phase 5 — Security hardening and public release
- Complete security review and threat-model sign-off.
- Audit extensions, WebUI, downloads, permissions and update chain.
- Run Chromium test suites plus Cyathium-specific unit/browser/UI tests.
- Compare performance and blocking quality against pinned baselines.
- Sign release artifacts and publish third-party notices and security policy.

## 11. Engineering risks and open research questions

1. Can the Rust engine be integrated cleanly with this exact Chromium revision and Windows build toolchain?
2. Does the library support all required filter-list syntax, or will the product need a compatibility layer?
3. Can the existing Subresource Filter ruleset format represent the selected filter features without large changes to Blink?
4. Which request paths are not covered by the first integration point, especially service workers, keepalive and prerender?
5. What is the minimum dependency-origin policy that keeps educational sites usable in strict Study Mode?
6. Which SafeSearch/restricted-mode controls remain enforceable after redirects and provider-side changes?
7. What signed update hosting and key-rotation model is affordable and maintainable?
8. What is the practical patch cadence for a small team tracking Chromium stable security releases?
9. How will the project test adult-category coverage without sending browsing history or page content to a remote service?
10. What benchmark corpus and false-positive threshold will justify a public claim of superiority over Brave?

## 12. Research references

### Chromium source and architecture
- [Chromium source checkout/build overview](https://github.com/ariX08/cyathium-browser/blob/main/docs/get_the_code.md)
- [Chromium browser UI architecture](https://github.com/ariX08/cyathium-browser/blob/main/chrome/browser/ui/README.md)
- [Chromium NavigationThrottle API](https://github.com/ariX08/cyathium-browser/blob/main/content/public/browser/navigation_throttle.h)
- [Chromium URLLoaderRequestInterceptor API](https://github.com/ariX08/cyathium-browser/blob/main/content/public/browser/url_loader_request_interceptor.h)
- [Chromium URL loader throttle integration](https://github.com/ariX08/cyathium-browser/blob/main/content/public/browser/url_loader_throttles.h)
- [Chromium Subresource Filter architecture](https://github.com/ariX08/cyathium-browser/blob/main/components/subresource_filter/README.md)
- [Chromium Windows build instructions](https://github.com/ariX08/cyathium-browser/blob/main/docs/windows_build_instructions.md)
- [Chromium sandbox design](https://github.com/chromium/chromium/blob/main/docs/design/sandbox.md)

### Filtering engines and lists
- [Brave adblock-rust repository](https://github.com/brave/adblock-rust)
- [Brave adblock-rust Rust API documentation](https://docs.rs/adblock/latest/adblock/)
- [EasyList repository and list descriptions](https://github.com/easylist/easylist)
- [uBlock Origin network filtering architecture](https://github.com/gorhill/uBlock/wiki/Overview-of-uBlock%27s-network-filtering-engine%3A-details)

### IP addressing and infrastructure
- [Cloudflare shared IP and Anycast documentation](https://developers.cloudflare.com/fundamentals/concepts/cloudflare-ip-addresses/)

### Competitive performance research
- [Brave adblock engine memory optimization, 5 January 2026](https://brave.com/privacy-updates/36-adblock-memory-reduction/)

---

**Research conclusion:** Cyathium should be built as a native Chromium product with a measured, context-aware request filter and a separate default-deny Study Mode policy. A static IP blocklist is not a credible foundation for ad blocking. The first engineering decision should be made by comparing a Brave adblock-rust integration prototype with Chromium's existing indexed Subresource Filter architecture, then validating the winner on Windows against pinned stock Chromium and Brave builds.

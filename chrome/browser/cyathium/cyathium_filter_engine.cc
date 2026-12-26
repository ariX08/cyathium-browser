// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/cyathium/cyathium_filter_engine.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <string_view>
#include <utility>

#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "net/base/schemeful_site.h"

namespace cyathium {
namespace {

constexpr size_t kMaximumRuleLength = 4096;
constexpr size_t kMaximumRules = 5000;

struct Rule {
  std::string pattern;
  std::vector<std::string> included_types;
  std::vector<std::string> excluded_types;
  std::vector<std::string> included_domains;
  std::vector<std::string> excluded_domains;
  bool exception = false;
  bool important = false;
  bool third_party = false;
  bool first_party = false;
  bool match_case = false;
  bool supported = true;
};

bool IsSeparator(char c) {
  const unsigned char value = static_cast<unsigned char>(c);
  return !std::isalnum(value) && c != '_' && c != '-' && c != '.' &&
         c != '%';
}

bool MatchFilterPattern(std::string_view pattern,
                        std::string_view text,
                        bool match_case,
                        bool start_anchored,
                        bool end_anchored) {
  if (pattern.empty()) {
    return false;
  }

  // Greedy wildcard matching avoids allocating a pattern-by-URL matrix on the
  // request hot path. An unanchored rule receives an implicit leading '*'.
  std::string unanchored_pattern;
  if (!start_anchored) {
    unanchored_pattern.reserve(pattern.size() + 1);
    unanchored_pattern.push_back('*');
    unanchored_pattern.append(pattern);
    pattern = unanchored_pattern;
  }

  size_t pattern_offset = 0;
  size_t text_offset = 0;
  size_t last_star = std::string_view::npos;
  size_t last_star_text_offset = 0;
  while (text_offset < text.size()) {
    if (pattern_offset == pattern.size()) {
      if (!end_anchored) {
        return true;
      }
      if (last_star != std::string_view::npos &&
          last_star_text_offset < text.size()) {
        text_offset = ++last_star_text_offset;
        pattern_offset = last_star + 1;
        continue;
      }
      return false;
    }

    const char token = pattern[pattern_offset];
    if (token == '*') {
      last_star = pattern_offset++;
      last_star_text_offset = text_offset;
      continue;
    }
    if (token == '^' &&
        (text_offset == text.size() || IsSeparator(text[text_offset]))) {
      ++pattern_offset;
      if (text_offset < text.size()) {
        ++text_offset;
      }
      continue;
    }

    char expected = token;
    char actual = text[text_offset];
    if (!match_case) {
      expected = base::ToLowerASCII(expected);
      actual = base::ToLowerASCII(actual);
    }
    if (expected == actual) {
      ++pattern_offset;
      ++text_offset;
      continue;
    }

    if (last_star != std::string_view::npos) {
      pattern_offset = last_star + 1;
      text_offset = ++last_star_text_offset;
      continue;
    }
    return false;
  }

  // A separator anchor can match the end of the URL without consuming a
  // character. Trailing wildcards also match an empty suffix.
  while (pattern_offset < pattern.size() &&
         (pattern[pattern_offset] == '*' || pattern[pattern_offset] == '^')) {
    ++pattern_offset;
  }
  return pattern_offset == pattern.size();
}

bool MatchDomain(std::string_view host, std::string_view domain) {
  if (domain.empty()) {
    return false;
  }
  if (domain.front() == '~') {
    domain.remove_prefix(1);
  }
  return host == domain ||
         (host.size() > domain.size() &&
          host.compare(host.size() - domain.size(), domain.size(), domain) ==
              0 &&
          host[host.size() - domain.size() - 1] == '.');
}

bool MatchesPattern(const Rule& rule, const GURL& url) {
  std::string pattern = rule.pattern;
  std::string target = url.spec();
  if (!rule.match_case) {
    pattern = base::ToLowerASCII(pattern);
    target = base::ToLowerASCII(target);
  }

  if (base::StartsWith(pattern, "||")) {
    const size_t host_start = 2;
    size_t host_end = pattern.find_first_of("/^*|", host_start);
    if (host_end == std::string::npos) {
      host_end = pattern.size();
    }
    const std::string_view host_pattern(pattern.data() + host_start,
                                        host_end - host_start);
    const std::string host = rule.match_case ? url.host()
                                             : base::ToLowerASCII(url.host());
    const bool host_matches =
        host_pattern.find('*') == std::string_view::npos
            ? MatchDomain(host, host_pattern)
            : MatchFilterPattern(host_pattern, host, rule.match_case,
                                 /*start_anchored=*/true,
                                 /*end_anchored=*/true);
    if (!host_matches) {
      return false;
    }

    std::string_view suffix(pattern.data() + host_end,
                            pattern.size() - host_end);
    if (suffix.empty() || suffix == "^") {
      return true;
    }
    if (suffix.front() == '^') {
      suffix.remove_prefix(1);
    }
    std::string path = url.path();
    if (url.has_query()) {
      path += "?" + url.query();
    }
    if (url.has_ref()) {
      path += "#" + url.ref();
    }
    return MatchFilterPattern(suffix, path, rule.match_case,
                              /*start_anchored=*/true,
                              /*end_anchored=*/false);
  }

  bool start_anchored = false;
  bool end_anchored = false;
  if (!pattern.empty() && pattern.front() == '|') {
    start_anchored = true;
    pattern.erase(pattern.begin());
  }
  if (!pattern.empty() && pattern.back() == '|') {
    end_anchored = true;
    pattern.pop_back();
  }
  return MatchFilterPattern(pattern, target, rule.match_case, start_anchored,
                            end_anchored);
}

bool MatchesDomainOptions(const Rule& rule, const GURL& document_url) {
  if (!rule.included_domains.empty()) {
    bool included = false;
    for (const auto& domain : rule.included_domains) {
      if (MatchDomain(document_url.host(), domain)) {
        included = true;
        break;
      }
    }
    if (!included) {
      return false;
    }
  }
  for (const auto& domain : rule.excluded_domains) {
    if (MatchDomain(document_url.host(), domain)) {
      return false;
    }
  }
  return true;
}

bool TypeMatches(std::string_view filter_type, std::string_view request_type) {
  if (filter_type == request_type) return true;
  if (filter_type == "stylesheet" && request_type == "style") return true;
  if (filter_type == "xmlhttprequest" && request_type.empty()) return true;
  if (filter_type == "subdocument" &&
      (request_type == "frame" || request_type == "iframe" ||
       request_type == "fencedframe" || request_type == "document")) return true;
  if (filter_type == "object" &&
      (request_type == "embed" || request_type == "object")) return true;
  if (filter_type == "media" &&
      (request_type == "audio" || request_type == "video" ||
       request_type == "track")) return true;
  return false;
}

bool MatchesTypeOptions(const Rule& rule, std::string_view type) {
  for (const auto& excluded : rule.excluded_types) {
    if (TypeMatches(excluded, type)) return false;
  }
  return rule.included_types.empty() ||
         std::ranges::any_of(rule.included_types, [&](const auto& included) {
           return TypeMatches(included, type);
         });
}

bool IsThirdParty(const GURL& request_url, const GURL& document_url) {
  if (!request_url.is_valid() || !document_url.is_valid()) {
    return false;
  }
  if (!request_url.SchemeIsHTTPOrHTTPS() ||
      !document_url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  return !net::SchemefulSite::IsSameSite(request_url, document_url);
}

bool ParseRule(std::string_view line, Rule* rule) {
  if (line.empty() || line.size() > kMaximumRuleLength ||
      line.front() == '!' || base::StartsWith(line, "[") ||
      line.find("##") != std::string_view::npos ||
      line.find("#@#") != std::string_view::npos) {
    return false;
  }

  if (base::StartsWith(line, "@@")) {
    rule->exception = true;
    line.remove_prefix(2);
  }

  const size_t options_offset = line.find('$');
  std::string_view pattern =
      options_offset == std::string_view::npos ? line
                                               : line.substr(0, options_offset);
  if (pattern.empty()) {
    rule->supported = false;
    return false;
  }
  rule->pattern = std::string(pattern);

  if (options_offset == std::string_view::npos) {
    return true;
  }

  const std::string options(line.substr(options_offset + 1));
  for (const std::string& option :
       base::SplitString(options, ",", base::TRIM_WHITESPACE,
                         base::SPLIT_WANT_NONEMPTY)) {
    if (option == "match-case") {
      rule->match_case = true;
    } else if (option == "third-party") {
      rule->third_party = true;
    } else if (option == "~third-party") {
      rule->first_party = true;
    } else if (option == "important") {
      rule->important = true;
    } else if (option == "script" || option == "image" ||
               option == "stylesheet" || option == "object" ||
               option == "xmlhttprequest" || option == "subdocument" ||
               option == "font" || option == "media" ||
               option == "document" || option == "main_frame" ||
               option == "websocket" || option == "other" ||
               option == "~script" || option == "~image" ||
               option == "~stylesheet" || option == "~object" ||
               option == "~xmlhttprequest" || option == "~subdocument" ||
               option == "~font" || option == "~media" ||
               option == "~document" || option == "~main_frame" ||
               option == "~websocket" || option == "~other") {
      if (option.front() == '~') {
        rule->excluded_types.push_back(option.substr(1));
      } else {
        rule->included_types.push_back(option);
      }
    } else if (base::StartsWith(option, "domain=")) {
      for (const std::string& domain :
           base::SplitString(option.substr(7), "|", base::TRIM_WHITESPACE,
                             base::SPLIT_WANT_NONEMPTY)) {
        if (!domain.empty() && domain.front() == '~') {
          rule->excluded_domains.push_back(
              base::ToLowerASCII(domain.substr(1)));
        } else {
          rule->included_domains.push_back(base::ToLowerASCII(domain));
        }
      }
    } else {
      // Redirects, CSP, removeparam, scriptlets, popup and unknown options
      // need their own implementation. Never partially apply such a rule.
      rule->supported = false;
      return false;
    }
  }
  return true;
}

bool RuleMatches(const Rule& rule, const FilterRequestContext& request) {
  if (!rule.supported || !request.url.SchemeIsHTTPOrHTTPS() ||
      !MatchesPattern(rule, request.url) ||
      !MatchesTypeOptions(rule, request.resource_type) ||
      !MatchesDomainOptions(rule, request.document_url)) {
    return false;
  }
  const bool third_party = IsThirdParty(request.url, request.document_url);
  if (rule.third_party && !third_party) {
    return false;
  }
  if (rule.first_party && third_party) {
    return false;
  }
  return true;
}

}  // namespace

class CyathiumFilterEngine::Impl {
 public:
  explicit Impl(const std::vector<std::string>& filter_texts) {
    size_t considered = 0;
    for (const std::string& text : filter_texts) {
      for (const std::string& line :
           base::SplitString(text, "\n", base::TRIM_WHITESPACE,
                             base::SPLIT_WANT_NONEMPTY)) {
        if (++considered > kMaximumRules) {
          ++unsupported_count_;
          return;
        }
        Rule rule;
        if (ParseRule(line, &rule)) {
          rules_.push_back(std::move(rule));
          ++supported_count_;
        } else if (!line.empty() && line.front() != '!' &&
                   !base::StartsWith(line, "[")) {
          ++unsupported_count_;
        }
      }
    }
  }

  FilterDecision Evaluate(const FilterRequestContext& request) const {
    const Rule* important_block = nullptr;
    const Rule* important_exception = nullptr;
    const Rule* ordinary_block = nullptr;
    const Rule* ordinary_exception = nullptr;
    for (const Rule& rule : rules_) {
      if (!RuleMatches(rule, request)) {
        continue;
      }
      if (rule.important) {
        (rule.exception ? important_exception : important_block) = &rule;
      } else {
        (rule.exception ? ordinary_exception : ordinary_block) = &rule;
      }
    }

    if (important_block) {
      return {true, important_block->pattern};
    }
    if (important_exception) {
      return {false, important_exception->pattern};
    }
    if (ordinary_exception) {
      return {false, ordinary_exception->pattern};
    }
    if (ordinary_block) {
      return {true, ordinary_block->pattern};
    }
    return {};
  }

  size_t supported_count() const { return supported_count_; }
  size_t unsupported_count() const { return unsupported_count_; }

 private:
  std::vector<Rule> rules_;
  size_t supported_count_ = 0;
  size_t unsupported_count_ = 0;
};

CyathiumFilterEngine::CyathiumFilterEngine(
    const std::vector<std::string>& filter_texts)
    : impl_(std::make_unique<Impl>(filter_texts)) {}
CyathiumFilterEngine::~CyathiumFilterEngine() = default;

FilterDecision CyathiumFilterEngine::Evaluate(
    const FilterRequestContext& request) const {
  return impl_->Evaluate(request);
}

size_t CyathiumFilterEngine::supported_rule_count() const {
  return impl_->supported_count();
}

size_t CyathiumFilterEngine::unsupported_rule_count() const {
  return impl_->unsupported_count();
}

}  // namespace cyathium

// Copyright 2026 The Cyathium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CYATHIUM_CYATHIUM_FILTER_ENGINE_H_
#define CHROME_BROWSER_CYATHIUM_CYATHIUM_FILTER_ENGINE_H_

#include <stddef.h>

#include <memory>
#include <string>
#include <vector>

#include "url/gurl.h"

namespace cyathium {

// A deliberately bounded ABP network-filter subset. Unsupported options are
// counted during compilation instead of being silently treated as supported.
struct FilterRequestContext {
  GURL url;
  GURL document_url;
  std::string resource_type;
};

struct FilterDecision {
  bool block = false;
  std::string rule;
};

class CyathiumFilterEngine {
 public:
  explicit CyathiumFilterEngine(const std::vector<std::string>& filter_texts);
  ~CyathiumFilterEngine();

  CyathiumFilterEngine(const CyathiumFilterEngine&) = delete;
  CyathiumFilterEngine& operator=(const CyathiumFilterEngine&) = delete;

  FilterDecision Evaluate(const FilterRequestContext& request) const;
  size_t supported_rule_count() const;
  size_t unsupported_rule_count() const;

 private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace cyathium

#endif  // CHROME_BROWSER_CYATHIUM_CYATHIUM_FILTER_ENGINE_H_

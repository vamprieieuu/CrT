#pragma once
#include "core.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace crtpixel {
struct EffectParameters {
  std::unordered_map<std::string,double> number;
  std::unordered_map<std::string,std::string> text;
  double get(const char* key,double fallback) const;
  std::string getText(const char* key,const std::string& fallback) const;
};
const std::vector<std::string>& effectIds();
// One stable native dispatch boundary for all 50 registry IDs. Values use
// the original UI control IDs; omitted values retain the C++ look defaults.
Image renderEffect(const std::string& id,const Image& input,const Context& context,const EffectParameters& params={});
}

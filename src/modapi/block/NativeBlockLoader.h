#pragma once

#include <map>
#include <string>

namespace modapi::inline block {

using BlockDefinitions = std::map<std::string, std::string, std::less<>>;

bool             installNativeBlockLoader();
BlockDefinitions snapshotNativeBlocks();

} // namespace modapi::inline block

#include "modapi/block/CustomBlockRegistry.h"
#include "modapi/block/NativeBlockLoader.h"

#include <algorithm>
#include <mutex>
#include <nlohmann/json.hpp>

namespace modapi::inline block {
namespace {
using Json = nlohmann::ordered_json;

std::mutex definitionsMutex;
BlockDefinitions definitions;
bool definitionsFrozen = false;

bool isIdentifierPart(std::string_view part) {
    return !part.empty() && std::ranges::all_of(part, [](char ch) {
        return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '.' || ch == '-';
    });
}

std::string_view blockIdentifier(Json const& json) {
    static Json::json_pointer const path{"/minecraft:block/description/identifier"};
    if (!json.contains(path) || !json.at(path).is_string()) return {};
    auto const id = std::string_view{json.at(path).get_ref<std::string const&>()};
    auto const colon = id.find(':');
    if (colon == id.npos || id.substr(0, colon) == "minecraft" || !isIdentifierPart(id.substr(0, colon))
        || !isIdentifierPart(id.substr(colon + 1))) return {};
    return id;
}
} // namespace

BlockDefinitions snapshotNativeBlocks() {
    std::scoped_lock lock{definitionsMutex};
    definitionsFrozen = true;
    return definitions;
}

struct CustomBlockRegistry::Impl {};

CustomBlockRegistry::CustomBlockRegistry() : pImpl(std::make_unique<Impl>()) {}
CustomBlockRegistry::~CustomBlockRegistry() = default;

CustomBlockRegistry& CustomBlockRegistry::getInstance() {
    static CustomBlockRegistry instance;
    return instance;
}

ll::Expected<> CustomBlockRegistry::registerBlock(std::string_view definitionJson) {
    auto const json = Json::parse(definitionJson, nullptr, false);
    auto const id = blockIdentifier(json);
    if (id.empty()) return ll::makeStringError("无效的方块定义");

    std::scoped_lock lock{definitionsMutex};
    if (definitionsFrozen || !definitions.try_emplace(std::string{id}, definitionJson).second) {
        return ll::makeStringError("方块定义重复或提交过晚");
    }
    return {};
}

} // namespace modapi::inline block

#pragma once
#include "modapi/Macros.h"
#include "modapi/block/base/ICustomBlock.h"
#include <ll/api/Expected.h>
#include <memory>
#include <string_view>

class ILevel;
struct StartGamePacketPayload;

namespace modapi::inline block {

class CustomBlockRegistry {
    struct Impl;
    std::unique_ptr<Impl> pImpl;

    CustomBlockRegistry();
    ~CustomBlockRegistry();

public:
    CustomBlockRegistry(CustomBlockRegistry const&)            = delete;
    CustomBlockRegistry& operator=(CustomBlockRegistry const&) = delete;

    MOD_NDAPI static CustomBlockRegistry& getInstance();

    MOD_NDAPI ll::Expected<> registerBlock(std::string_view definitionJson);

    [[nodiscard]] ll::Expected<> registerBlock(ICustomBlock const& block) {
        return registerBlock(block.getDefinitionJson());
    }

    MOD_NDAPI bool isBlockLoaded(ILevel const& level, std::string_view identifier) const;

    MOD_NDAPI bool isBlockAdvertised(StartGamePacketPayload const& payload, std::string_view identifier) const;
};

} // namespace modapi::inline block

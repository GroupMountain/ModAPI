#include "modapi/block/CustomBlockRegistry.h"

#include <algorithm>
#include <mc/network/packet/StartGamePacketPayload.h>
#include <mc/world/actor/DefinitionEvent.h>
#include <mc/world/level/BlockPalette.h>
#include <mc/world/level/ILevel.h>
#include <mc/world/level/block/Block.h>
#include <mc/world/level/block/BlockType.h>
#include <mc/world/level/block/definition/BlockDefinition.h>
#include <mc/world/level/block/definition/BlockDefinitionGroup.h>
#include <mc/world/level/block/definition/BlockPermutationDescription.h>
#include <mc/world/level/block/definition/ServerBlockProperty.h>
#include <mc/world/level/block/registry/BlockTypeRegistry.h>

namespace modapi::inline block {

bool CustomBlockRegistry::isBlockLoaded(ILevel const& level, std::string_view identifier) const {
    auto const* definitions = level.getBlockDefinitions();
    if (!definitions) return false;
    auto const found = definitions->mBlockDefinitions->find(std::string{identifier});
    if (found == definitions->mBlockDefinitions->end() || !found->second) return false;

    auto const& types = *level.getBlockTypeRegistry()->mBlockLookupMap;
    auto const  type  = types.find(HashedString{identifier});
    if (type == types.end() || !type->second) return false;
    auto const&  permutations = *type->second->mBlockPermutations;
    Block const* defaultState = type->second->mDefaultState;
    if (!defaultState || permutations.empty()) return false;

    auto const& palette = level.getBlockPalette();
    if (&palette.getBlock(defaultState->mNetworkId) != defaultState) return false;
    return std::ranges::all_of(permutations, [&](auto const& permutation) {
        return permutation && &palette.getBlock(permutation->mNetworkId) == permutation.get();
    });
}

bool CustomBlockRegistry::isBlockAdvertised(StartGamePacketPayload const& payload, std::string_view identifier) const {
    return std::ranges::any_of(*payload.mBlockProperties, [&](ServerBlockProperty const& property) {
        return property.mName.get() == identifier;
    });
}

} // namespace modapi::inline block

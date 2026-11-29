#include "modapi/block/NativeBlockLoader.h"

#include <limits>
#include <ll/api/memory/Hook.h>
#include <mc/resources/Pack.h>
#include <mc/resources/PackInstance.h>
#include <mc/resources/PackLoadContext.h>
#include <mc/resources/ResourcePack.h>
#include <mc/resources/ResourcePackManager.h>
#include <mc/scripting/modules/PackManifest.h>
#include <mc/world/actor/DefinitionEvent.h>
#include <mc/world/level/block/definition/BlockDefinition.h>
#include <mc/world/level/block/definition/BlockDefinitionGroup.h>
#include <mc/world/level/block/definition/BlockPermutationDescription.h>

namespace modapi::inline block {
namespace {
constexpr auto LoadGroupSymbol =
    ll::memory::SymbolView{"?loadResources@BlockDefinitionGroup@@QEAAXAEBVResourcePackManager@@AEBVExperiments@@V?$"
                           "NonOwnerPointer@VLinkedAssetValidator@@@Bedrock@@@Z"};

void injectBlocks(
    BlockDefinitionGroup&                                 group,
    ResourcePackManager const&                            manager,
    Experiments const&                                    experiments,
    Bedrock::NonOwnerPointer<LinkedAssetValidator> const& validator,
    BlockDefinitions const&                               definitions
) {
    bool foundContext = false;
    manager.iteratePacks([&](PackInstance const& instance) {
        if (foundContext) return;
        auto const& pack = instance.mPack.get();
        if (!pack->mImpl->mIsBaseGamePack || pack->mImpl->mPack->mManifest->mPackType != PackType::Behavior) return;
        foundContext = true;
        PackLoadContext context(instance, experiments, validator);
        for (auto const& [id, json] : definitions) {
            if (group.mBlockDefinitions->contains(id)) continue;
            auto file            = id;
            file[file.find(':')] = '@';
            auto definition =
                group.loadResource(json, Core::PathBuffer<std::string>{"blocks/" + file + ".json"}, "modapi", context);
            if (!definition || definition->mDescription->mIdentifier.get() != id) continue;
            auto& numericId = definition->mDescription->mVanillaBlockData->mBlockID;
            if (numericId != -1 || group.mLastBlockId < 0 || group.mLastBlockId >= std::numeric_limits<short>::max())
                continue;
            numericId = ++group.mLastBlockId;
            group.mBlockDefinitions->try_emplace(id, std::move(definition));
        }
    });
}

LL_TYPE_INSTANCE_HOOK(
    LoadNativeBlocks,
    ll::memory::HookPriority::Normal,
    BlockDefinitionGroup,
    LoadGroupSymbol,
    void,
    ResourcePackManager const&                     manager,
    Experiments const&                             experiments,
    Bedrock::NonOwnerPointer<LinkedAssetValidator> validator
) {
    origin(manager, experiments, validator);
    auto const definitions = snapshotNativeBlocks();
    if (!definitions.empty()) injectBlocks(*this, manager, experiments, validator, definitions);
}
} // namespace

bool installNativeBlockLoader() {
    constexpr char const* required[] = {
        LoadGroupSymbol.raw().data(),
        "?iteratePacks@ResourcePackManager@@QEBAXAEBV?$function@$$A6AXAEBVPackInstance@@@Z@std@@@Z",
        "??0PackLoadContext@@QEAA@AEBVPackInstance@@AEBVExperiments@@V?$NonOwnerPointer@VLinkedAssetValidator@@@"
        "Bedrock@@@Z",
        "??1PackLoadContext@@QEAA@XZ",
        "??1BlockDefinition@@QEAA@XZ",
        "?loadResource@BlockDefinitionGroup@@QEAA?AV?$unique_ptr@UBlockDefinition@@U?$default_delete@UBlockDefinition@@"
        "@std@@@std@@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@3@AEBV?$PathBuffer@V?$basic_string@DU?$"
        "char_traits@D@std@@V?$allocator@D@2@@std@@@Core@@AEBV43@AEAVPackLoadContext@@@Z"
    };
    for (auto const* symbol : required) {
        if (!ll::memory::SymbolView{symbol}.resolve(true)) return false;
    }
    return LoadNativeBlocks::hook() == 0;
}
} // namespace modapi::inline block

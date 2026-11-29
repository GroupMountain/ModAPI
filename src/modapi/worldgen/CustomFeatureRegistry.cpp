#include "modapi/worldgen/CustomFeatureRegistry.h"
#include "modapi/core/Gloabl.h"
#include "modapi/worldgen/LocalData.h"
#include <ll/api/base/Containers.h>
#include <ll/api/io/Logger.h>
#include <ll/api/memory/Hook.h>
#include <mc/server/PropertiesSettings.h>
#include <mc/world/level/levelgen/feature/registry/FeatureRegistry.h>
#include <mc/world/level/levelgen/feature/registry/VanillaFeatures.h>
#include <utility>

namespace modapi::inline worldgen {
namespace {
auto& pendingFeatures() {
    static ll::DenseMap<std::string, std::unique_ptr<IFeature>> features;
    return features;
}
} // namespace

LL_TYPE_INSTANCE_HOOK(
    ClientGenerationHook,
    HookPriority::Normal,
    PropertiesSettings,
    &PropertiesSettings::$ctor,
    void*
) {
    auto* result = origin();
    if (result) static_cast<PropertiesSettings*>(result)->mClientSideGenerationEnabled = false;
    return result;
}

LL_STATIC_HOOK(
    VanillaFeaturesRegisterFeaturesHook,
    HookPriority::Normal,
    &VanillaFeatures::registerFeatures,
    void,
    FeatureRegistry&       registry,
    BaseGameVersion const& baseGameVersion,
    Experiments const&     experiments
) {
    for (auto& [identifier, feature] : pendingFeatures()) {
        if (!feature) continue;
        registry._registerFeature(identifier, std::move(feature));
        getLogger().info("[worldgen] 已注册自定义特征：{}", identifier);
        getLogger().flush();
    }
    origin(registry, baseGameVersion, experiments);
}

struct CustomFeatureRegistry::Impl {
    ll::memory::HookRegistrar<ClientGenerationHook, VanillaFeaturesRegisterFeaturesHook> mHooks;
};

CustomFeatureRegistry::CustomFeatureRegistry() {
    LocalData::init();
    pImpl = std::make_unique<Impl>();
}

CustomFeatureRegistry&
CustomFeatureRegistry::registerFeature(std::string_view identifier, std::unique_ptr<IFeature> feature) {
    pendingFeatures().emplace(identifier, std::move(feature));
    return *this;
}

CustomFeatureRegistry& CustomFeatureRegistry::registerFeatureRule(
    std::string_view identifier,
    std::vector<std::string> const&,
    CustomFeatureRule
) {
    // 26.60.5 SDK 的 Puv::LoadResult<T> 是空占位，不能用它转发解析函数的返回值。
    // 保留旧 DLL 入口供现有插件加载，但不要安装解析 Hook 或创建规则代理。
    getLogger().warn("[worldgen] 26.60 暂未启用 C++ 放置规则，已跳过：{}", identifier);
    return *this;
}

CustomFeatureRegistry& CustomFeatureRegistry::getInstance() {
    static auto instance = std::make_unique<CustomFeatureRegistry>();
    return *instance;
}
} // namespace modapi::inline worldgen

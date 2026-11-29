#include "modapi/worldgen/ICustomFeature.h"
#include "modapi/worldgen/LocalData.h"

namespace modapi::inline worldgen {

ICustomFeature::ICustomFeature()  = default;
ICustomFeature::~ICustomFeature() = default;
std::optional<BlockPos> ICustomFeature::place(IFeature::PlacementContext const& context) const {
    auto const& local = LocalData::getInstance();
    if (local.mBlockSource) {
        BlockHelper helper(local.mBlockSource);
        return this->place(helper, context.mPos, context.mRandom);
    }
    if (local.mLevelChunk) {
        BlockHelper helper(local.mLevelChunk);
        return this->place(helper, context.mPos, context.mRandom);
    }
    return std::nullopt;
}

} // namespace modapi::inline worldgen
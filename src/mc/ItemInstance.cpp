#include <mc/deps/core/math/Matrix.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemInstance.h>
#include <mc/world/item/ItemStackBase.h>

// 服务端没有物品渲染变换，派生物品的虚表仍需要默认实现。
Matrix Item::getItemTransform(ItemTransformType, float) const {
    Matrix result;
    result._m = glm::mat4(1.0f);
    return result;
}

ItemInstance& ItemInstance::operator=(ItemInstance const& rhs) {
    ItemStackBase::operator=(rhs);
    return *this;
}

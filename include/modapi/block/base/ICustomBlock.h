#pragma once
#include <string_view>

namespace modapi::inline block {

// 提供完整的 Bedrock 方块 JSON；注册时复制内容，不持有调用方的对象。
class ICustomBlock {
public:
    virtual ~ICustomBlock() = default;

    [[nodiscard]] virtual std::string_view getDefinitionJson() const = 0;
};

} // namespace modapi::inline block

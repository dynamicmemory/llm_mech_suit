#pragma once

#include "types.hpp"

struct ChatModel {
    virtual ~ChatModel() = default;

    virtual ModelResponse generate(const ModelRequest &request) = 0;
};

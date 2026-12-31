#pragma once

#include "model_info.hpp"
#include "chat_model.hpp"

#include <memory>
#include <string>
#include <vector>

class Provider {
public:
    virtual ~Provider() = default;
    virtual std::string name() const = 0;
    virtual bool test_connection() = 0;
    virtual std::vector<ModelInfo> list_models() = 0;
    virtual std::unique_ptr<ChatModel> create_model(const std::string &model_id) = 0;
};

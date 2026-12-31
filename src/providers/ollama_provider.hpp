#pragma once 

#include "provider.hpp"

#include <string>

class OllamaProvider : public Provider {
public:
    explicit OllamaProvider(std::string endpoint = "http://localhost:11434/");

    std::string name() const override;
    bool test_connection() override;
    std::vector<ModelInfo> list_models() override;

    std::unique_ptr<ChatModel> create_model(const std::string &model_id) override;

private:
    std::string endpoint;
};

#pragma once 

#include "types.hpp"
#include "chat_model.hpp"

struct OllamaChatModel : ChatModel {
    OllamaChatModel(std::string model, std::string endpoint = "http://localhost:11434/");

    ModelResponse generate(const ModelRequest &request) override;

private:
    Json build_request(const ModelRequest &request);
    ModelResponse parse_response(const Json &response);

    std::string model;
    std::string endpoint;
};

#pragma once 

#include "types.hpp"
#include "chat_model.hpp"

#include <vector>
#include <memory>

struct AgentResult {
    // std::vector<ModelResponse> responses;
    // std::vector<PayloadItem> output;
    Message response;
    std::optional<std::string> error;
    bool finished = false;
};

struct AgentContext {
    std::vector<PayloadItem> history; 
    std::size_t model_calls = 0;

    void increment_calls() { model_calls++; }
};


class Agent {
public:
    Agent();
    explicit Agent(std::unique_ptr<ChatModel> model);

    void set_model(std::unique_ptr<ChatModel> model);

    AgentResult run(const Message &msg);

private:
    void setup_tools();

    void step();
    ModelResponse think(ModelRequest &request);
    void act(const ModelResponse &response);

    ModelRequest prepare_request();
    Message extract_response();
    bool is_finished();

    std::unique_ptr<ChatModel> model;
    AgentContext context;
};

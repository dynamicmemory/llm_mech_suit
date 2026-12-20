#pragma once 

#include "types.hpp"
#include "chat_model.hpp"
#include "base_tool.hpp"

#include <vector>
#include <memory>
#include <unordered_map>


enum class AgentStatus{ RUNNING, FINISHED, FAILED };

struct AgentResult {
    // std::vector<ModelResponse> responses;
    // std::vector<PayloadItem> output;
    Message response;
    AgentStatus status = AgentStatus::RUNNING;
    std::optional<std::string> error;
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
    void register_tool(std::unique_ptr<BaseTool> tool);

    void step(AgentResult &result);
    ModelResponse think(ModelRequest &request);
    void act(const ModelResponse &response);

    ModelRequest prepare_request();
    Message extract_response();
    bool is_final_result();
    bool is_finished();

    std::unique_ptr<ChatModel> model;
    std::vector<std::unique_ptr<BaseTool>> tools;

    AgentContext context;
    std::unordered_map<std::string, BaseTool*> tool_map;
};

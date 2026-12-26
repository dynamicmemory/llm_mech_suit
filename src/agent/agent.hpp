#pragma once 

#include "types.hpp"
#include "chat_model.hpp"
#include "base_tool.hpp"

#include <vector>
#include <memory>
#include <unordered_map>


// enum class AgentStatus{ RUNNING, FINISHED, FAILED };

struct AgentConfig {
    std::unique_ptr<ChatModel> model = nullptr;
    std::string instructions = "You are a helpful assistant.";
    int max_steps = 100;
    std::vector<std::unique_ptr<BaseTool>> tools;
};

struct AgentResult {
    // std::vector<ModelResponse> responses;
    // std::vector<PayloadItem> output;
    // Message response;
    // AgentStatus status = AgentStatus::RUNNING;
    // std::optional<std::string> error;
    RunContext context;
};

// struct AgentContext {
//     std::vector<ExecutionItem> history; 
// };


class Agent {
public:
    Agent();
    explicit Agent(AgentConfig config);

    void set_model(std::unique_ptr<ChatModel> model);

    AgentResult run(const Message &msg, RunContext context = {});

private:
    void setup_tools();
    void register_tool(std::unique_ptr<BaseTool> tool);

    void step(RunContext &context);
    ModelResponse think(ModelRequest &request);
    std::vector<ToolResult> act(const std::vector<ToolCall> &tool_calls);

    ModelRequest prepare_request(RunContext &context);
    std::optional<Message> extract_response(const Event &event);
    bool is_final_result(const Event &event);
    bool is_finished(); // TODO: REMOVE

    std::unique_ptr<ChatModel> model;
    std::string instructions;
    std::size_t max_steps;
    std::vector<std::unique_ptr<BaseTool>> tools;

    // AgentContext context;
    std::unordered_map<std::string, BaseTool*> tool_map;
};

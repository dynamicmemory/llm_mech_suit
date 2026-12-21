#include "agent.hpp"
#include "ollama_chat_model.hpp"

#include <utility>
#include <stdexcept>
#include <iostream>

int AGENT_DEBUG = 0;

// Default llm when none is supplied
Agent::Agent() : Agent(AgentConfig{}) {}

// Used when a specific llm is provided 
Agent::Agent(AgentConfig config) : 
    model(config.model ? std::move(config.model) : std::make_unique<OllamaChatModel>()), 
    instructions(std::move(config.instructions)),
    max_steps(std::move(config.max_steps)),
    tools(std::move(config.tools)) {
        setup_tools();
    }
  
AgentResult Agent::run(const Message &msg) {
    AgentResult result;

    // Append users message to the agents chat history 
    context.history.push_back(msg);
     
    // TODO: Check history for already retrieved or generated response to just 
    //       instantly return without needing the llm

    // Main loop for the agent
    int current_steps = 0;
    try {
        while (result.status == AgentStatus::RUNNING) { 
            if (current_steps >= max_steps) {
                result.status = AgentStatus::FAILED;
                result.error = "Maximum agent steps exceeded";
                break;
            }

            ++current_steps;
            step(result);

            if (result.status == AgentStatus::FAILED)
                break;

            if (is_final_result()) {
                result.status = AgentStatus::FINISHED;
                break;
            }
        }
    }
    catch (const std::exception &e) {
        result.status = AgentStatus::FAILED;
        result.error = e.what();
    }

    // TODO: After run callbacks (in the future)

    result.response = extract_response();

    return result;
}

/* Builds the user request for the LLM using all available history information*/
ModelRequest Agent::prepare_request() {
    ModelRequest request;

    // Adds agent personal instructions to the model request
    if (!instructions.empty())
        request.instructions.push_back(instructions);

    // TODO: Add skills here? (in the future)
    
    // Adds all the tools to the model request
    for (const auto &tool : tools)
    request.tools.push_back(tool.get());

    // Adds the whole agent message history to the model request
    request.contents = this->context.history;

    return request;
}

/* Get the final message returned from the LLM once it has finished answering*/
Message Agent::extract_response() {
    if (context.history.empty())
        return {};

    const auto *message = std::get_if<Message>(&context.history.back());

    if (message && message->role == "assistant")
        return *message;
    
    return {};
}

/* One step in the agent loop */
void Agent::step(AgentResult &result) {
    ModelRequest request = prepare_request();
    std::optional<ModelResponse> response;
    
    // TODO: Pre llm callbacks (not implemented yet)

    // If no callbacks intercepted the request, call the llm 
    if (!response.has_value()) {
        if (AGENT_DEBUG) std::cout << "\n[AGENT_DEBUG] Sending request...with " <<
            request.tools.size() << " tools\n";


        response = think(request);

        if (AGENT_DEBUG) std::cout << "[AGENT_DEBUG] Response received.\n" << std::endl;
    }

    // Check for an error return from the llm, either message or toolcall
    if (response->error_msg.has_value()) {
        result.status = AgentStatus::FAILED;
        result.error = response->error_msg;
        return;
    }

    for (const auto &item : response->contents)
        context.history.push_back(item);

    // Create a vector of tool calls returned from the llm
    std::vector<ToolCall> tool_calls;
    for (const auto &item : response->contents)
        if (const auto *call = std::get_if<ToolCall>(&item)) {
            if (AGENT_DEBUG) 
                std::cout << "[LLM] Requested tool: " << call->name << 
                    " | Arguments: " << call->arguments.dump(2) << '\n';

            tool_calls.push_back(*call);
        }

    // Execute tools and preseve their results  
    if (!tool_calls.empty()) {
        std::vector<ToolResult> results = act(tool_calls);

        if (AGENT_DEBUG) 
            std::cout << "[AGENT_DEBUG] Executed " << results.size() << " tool calls\n";

        for (const auto &item : results)
            context.history.push_back(item);
    }
    
    context.increment_calls();
}

/**/
ModelResponse Agent::think(ModelRequest &request) {
    // Calls llm to analyze the sitch, and decide next action
    // Send request to the llm
    return model->generate(request);
}

/**/
std::vector<ToolResult> Agent::act(const std::vector<ToolCall> &tool_calls) {
    // executes tools selected by llm and gets their results
    std::vector<ToolResult> results;

    // Search the tool map for the tools 
    for (const auto &call : tool_calls) {
        auto it = tool_map.find(call.name);

        // Couldnt find the tools name / it doesnt exist
        if (it == tool_map.end()) {
            results.push_back({
                    call.id, 
                    call.name, 
                    ToolStatus::FAILURE, 
                    { Json("Unknown tool: " + call.name) }
            });

            continue;
        }

        BaseTool *tool = it->second;

        // TODO: Add tool confirmation if dangerous tool (in the future)

        std::optional<ToolResult> tool_response;

        // TODO: Add before tool callbacks (in the future)

        if (!tool_response.has_value())
            try {
                tool_response = tool->execute(call.arguments);
            }
            catch (const std::exception &e) {
                tool_response = ToolResult(
                        call.id, call.name, 
                        ToolStatus::FAILURE, 
                        { Json(e.what()) 
                });  
            }

        ToolResult tool_result = std::move(*tool_response);
        // Preserve the id and name from the original LLM call
        tool_result.tool_call_id = call.id;
        tool_result.name = call.name;

        // TODO: After tool callbacks (in the future)

        results.push_back(tool_result);
    }

    return results;
}
        
bool Agent::is_final_result() {
    if (context.history.empty())
        return false;

    const auto *message = std::get_if<Message>(&context.history.back());

    return message && message->role == "assistant";
}

void Agent::setup_tools() {
    // Register all tools passed into the agent into its tool map
    for (const auto &tool : tools) {
        if (!tool)
            throw std::invalid_argument("Null tool provided");
        auto [it, inserted] = tool_map.emplace(tool->tool_name(), tool.get());

        if (!inserted)
            throw std::invalid_argument("Duplicate tool: " + tool->tool_name());
    }
}

void Agent::set_model(std::unique_ptr<ChatModel> model) {
    this->model = std::move(model);
}

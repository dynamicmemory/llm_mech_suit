#include "agent.hpp"
#include "ollama_chat_model.hpp"
#include "session.hpp"

#include <utility>
#include <stdexcept>
#include <iostream>

int AGENT_DEBUG = 1;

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
  
AgentResult Agent::run(const Message &msg, Session &session) {
    RunContext run_context(session);
    // AgentResult result;

    // Record the users prompt 
    Event user_event;
    user_event.author = "user";
    user_event.content.push_back(msg);
    run_context.add_event(std::move(user_event));

    // Append users message to the agents chat history 
    // context.history.push_back(msg); //TODO:
     
    // TODO: Check history for already retrieved or generated response to just 
    //       instantly return without needing the llm

    // Main loop for the agent
    try {
        while (run_context.status == RunStatus::RUNNING) { 
            if (run_context.current_step >= max_steps) {
                run_context.status = RunStatus::FAILED;
                run_context.error = "Maximum agent steps exceeded";
                break;
            }
            
            // Take a step 
            step(run_context);

            if (run_context.status != RunStatus::RUNNING)
                break;

            if (!run_context.session.events.empty()) {
                const Event &last_event = run_context.session.events.back();

                if (is_final_result(last_event)) {
                    run_context.final_result = extract_response(last_event);
                    run_context.status = RunStatus::FINISHED;
                }
            }
        }
    }
    catch (const std::exception &e) {
        run_context.status = RunStatus::FAILED;
        run_context.error = e.what();
    }

    // TODO: After run callbacks (in the future)

    return AgentResult{std::move(run_context)};
}

/* One step in the agent loop */
void Agent::step(RunContext &run_context) {
    ModelRequest request = prepare_request(run_context);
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
        run_context.status = RunStatus::FAILED;
        run_context.error = response->error_msg;
        return;
    }

    // for (const auto &item : response->contents) TODO:
    //     context.history.push_back(item);

    // Record the LLM response
    Event response_event;
    response_event.author = "agent";
    response_event.content = response->contents;
    run_context.add_event(std::move(response_event));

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

        Event tool_event;
        tool_event.author = "agent";

        if (AGENT_DEBUG) 
            std::cout << "[AGENT_DEBUG] Executed " << results.size() << " tool calls\n";

        for (const auto &item : results)
            tool_event.content.push_back(item); 

        run_context.add_event(std::move(tool_event));
    }

    run_context.increment_step();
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

/* Builds the user request for the LLM using all available history information*/
ModelRequest Agent::prepare_request(RunContext &run_context) {
    ModelRequest request;

    // Adds agent personal instructions to the model request
    if (!instructions.empty())
        request.instructions.push_back(instructions);

    // TODO: Add skills here? (in the future)
    
    // Adds all the tools to the model request
    for (const auto &tool : tools)
    request.tools.push_back(tool.get());

    // Adds the whole agent message history to the model request
    for (const auto &event : run_context.session.events) 
        request.contents.insert(
                request.contents.end(), 
                event.content.begin(), 
                event.content.end()
        );

    return request;
}

/* Get the final message returned from the LLM once it has finished answering*/
std::optional<Message> Agent::extract_response(const Event &event) {
    for (const auto &item : event.content) {
        const auto *message = std::get_if<Message>(&item);

        if (message && message->role == "assistant")
            return *message;
    }

    return std::nullopt; 
}

/*Checks to see if there are any toolcalls to make or results to process, else finished*/
bool Agent::is_final_result(const Event &event) {
    for (const auto &item : event.content)
        if (std::holds_alternative<ToolCall>(item) || 
                std::holds_alternative<ToolResult>(item))
            return false;

    return extract_response(event).has_value();
}

/* Helper function to setup and agents tools from user passed in tools */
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

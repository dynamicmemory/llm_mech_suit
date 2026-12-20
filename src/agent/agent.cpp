#include "agent.hpp"
#include "ollama_chat_model.hpp"

#include <utility>
#include <stdexcept>

// Default llm when none is supplied
Agent::Agent() : model(std::make_unique<OllamaChatModel>()) {}

// Used when a specific llm is provided 
Agent::Agent(std::unique_ptr<ChatModel> model) : model(std::move(model)) {}

// TODO: AgentResult may be redundant atm
AgentResult Agent::run(const Message &msg) {
    AgentResult result;

    // Append users message to the agents chat history 
    context.history.push_back(msg);
     
    // TODO: Add pre llm context control like summarization, compact, etc
    // prepare_blah_blah()

    // TODO: Check history for already retrieved or generated response to just 
    //       instantly return without needing the llm

    // TODO: Temp stopping condition
    while (result.status == AgentStatus::RUNNING) { 
        step(result);
    }

    // TODO: Extract final result, handle error, return 
    result.response = extract_response();

    return result;
}

/* Builds the user request for the LLM using all available history information*/
ModelRequest Agent::prepare_request() {
    ModelRequest request;

    // TODO: goes through history and builds request for the llm, currently just 
    //       send the whole conversation until rag/compaction/summaries/memories/etc
    request.contents = this->context.history;

    return request;
}

/* Get the final message returned from the LLM once it has finished answering*/
Message Agent::extract_response() {
    for (auto it=context.history.rbegin(); it!=context.history.rend(); ++it) {
        if (const auto *message = std::get_if<Message>(&*it))
            if (message->role == "assistant")
                return *message;
    }
    return {};
}

/* One step in the agent loop */
void Agent::step(AgentResult &result) {
    // Thinks
    ModelRequest request = prepare_request();
    ModelResponse response = think(request);
    context.increment_calls();

    // TODO: Check if a tool call or result or message or finished? returned
    //       for now no tools are implemented so just call act as passthru
    // Acts
    // if (toolcall)
        act(response);

    // TODO: If act returns an error... hmmm we need to handle that, currently 
    ///      act just returns on an error and we wouldnt know.
    
    // TODO: Maybe add a toolcall that checks if the prompt was answered? is_finished 
    //       sets status to finished before return? 
    result.status = AgentStatus::FINISHED;
}

ModelResponse Agent::think(ModelRequest &request) {
    // Calls llm to analyze the sitch, and decide next action
    // Send request to the llm
    return model->generate(request);
}

void Agent::act(const ModelResponse &response) {
    // executes tools selected by llm and gets their results
    // TODO: Toolcall + whatever else needs acting

    // TODO: Temporary
    if (response.error.has_value())
        return;

    for (const auto &item : response.contents)
        context.history.push_back(item);
}

bool Agent::is_final_result() {
    // TODO: Check if response has a toolcall or toolresult
    // TODO: Return true if no calls or results 
    // TODO: Check the calls or results for errors? and return false
    // TODO: Could just set the AgentResult status to running or whatever instead of bool
    // TODO: Also add check_complete_tool
    return true;
}

// TODO: Marked for removal, replaced by is_final_result()
bool Agent::is_finished() {
    // if the agent has answered the question, ran into an error thats unsavable, 
    // or hit the max limit of calls i.e 100? 1000? ,etc, then true, else false 
    return true;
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



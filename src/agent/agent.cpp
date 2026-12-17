#include "agent.hpp"
#include "ollama_chat_model.hpp"

#include <utility>

// Default llm when none is supplied
Agent::Agent() : model(std::make_unique<OllamaChatModel>()) {}

// Used when a specific llm is provided 
Agent::Agent(std::unique_ptr<ChatModel> model) : model(std::move(model)) {}

ModelResponse Agent::run(const Message &msg) {
    // Append users message to the agents chat history 
    history.push_back(msg);
     
    // Build a request, adding all message history so far 
    ModelRequest request; 
    request.messages = history;

    // TODO: Add pre llm context control like summarization, compact, etc

    // Send request to the llm
    ModelResponse response = model->generate(request);

    // TODO: Handle what should happen on normal chat error
    if (!response.error.has_value())
        for (const PayloadItem &item: response.contents)
            if (const auto *message = std::get_if<Message>(&item))
                history.push_back({message->role, message->content});

    return response;
}

void Agent::set_model(std::unique_ptr<ChatModel> model) {
    this->model = std::move(model);
}

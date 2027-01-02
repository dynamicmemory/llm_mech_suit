#include "agent_runner.hpp"
#include "calculator_tool.hpp"

#include <utility>

AgentResult run_agent(ProviderManager &provider_manager, Session &session, 
                      const std::string &message, const std::string &provider, 
                      const std::string &model_id ){ 

    AgentConfig config;

    config.model = provider_manager.create_model(provider, model_id);
    config.tools.push_back(std::make_unique<CalculatorTool>());

    Agent agent(std::move(config));

    Message user_message{"user", message};
    session.provider = provider;
    session.model_id = model_id;

    const std::size_t first_new_event = session.events.size();
    AgentResult result = agent.run(user_message, session);

    for (std::size_t i = first_new_event; i < session.events.size(); ++i) {
        Event &event = session.events[i];

        if (event.author != "agent")
            continue;

        bool is_model_response = false;

        for (const auto &item : event.content) 
            if (std::holds_alternative<Message>(item) ||
                std::holds_alternative<ToolCall>(item)) {
                is_model_response = true;
                break;
                }

        if (is_model_response) {
            event.metadata["provider"] = provider;
            event.metadata["model_id"] = model_id;
        }
    }
    return result;
}

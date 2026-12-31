#include "agent.hpp"
#include "session.hpp"

#include "session_manager.hpp"
#include "calculator_tool.hpp"

#include "serialize_types.hpp"

#include "provider_registry.hpp"
#include "provider_config_store.hpp"

#include <iostream>

void run_loop(Agent &agent);


int main(void) {
    std::cout << "LLM-Mech-Suit." << '\n';
    ProviderConfigStore config_store;
    config_store.load();
    ProviderRegistry registry;

    for (const auto &config : config_store.get_configs()) {
        if (!config.enabled)
            continue;

        registry.register_provider(create_provider(config));
    }

    // Test registered providers
    for (const auto &name : registry.list_providers()) {
        std::cout << "Provider: " << name << '\n';

        Provider *provider = registry.get_provider(name);

        std::cout << "Connection: "
            << provider->test_connection() << '\n';
    }

    // Test aggregated model discovery
    for (const auto &model : registry.list_models()) {
        std::cout << model.provider << " | "
            << model.id << " | "
            << model.display_name << '\n';
    }
    return 0;
}

void run_loop(Agent &agent) {
    // std::vector<Message> messages;
    Session session;
    while (true) {
        std::cout << "[User] >> ";
        std::string input;
        std::getline(std::cin, input);

        if (input == "quit")
            break;

        Message msg = {"user", input};
        // messages.push_back(msg);
        AgentResult result = agent.run(msg, session);

        if (result.context.status == RunStatus::FINISHED && 
                result.context.final_result.has_value()) {

            const Message &response = *result.context.final_result;

            std::cout << "[" << response.role 
                << "] >> " << response.content << '\n';
        }
        else { 
            std::cout << "Agents failed: " << 
                result.context.error.value_or("Uknown_error") << 
                '\n';
        }
    }
}

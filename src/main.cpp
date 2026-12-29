#include "agent.hpp"
#include "session.hpp"

#include "session_manager.hpp"
#include "calculator_tool.hpp"

#include "serialize_types.hpp"
#include <iostream>

void run_loop(Agent &agent);


int main(void) {
    std::cout << "LLM-Mech-Suit." << '\n';

    // std::vector<std::unique_ptr<BaseTool>> tools;
    // tools.push_back(std::make_unique<CalculatorTool>());
    // AgentConfig config; 
    // config.tools = std::move(tools);

    // Agent agent(std::move(config));
    // run_loop(agent); 

    SessionManager manager;
    
    for (const auto& id : manager.list()) {
        Session& session = manager.get_or_create(id);

        std::cout << session.name << '\n';

        for (const auto& event : session.events) {
            for (const auto& item : event.content) {
                if (const auto* message = std::get_if<Message>(&item))
                    std::cout << "  " << message->content << '\n';
            }
        }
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

#include "agent.hpp"
#include "session.hpp"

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

    Session session;
    session.name = "Test conversation";

    Event event;
    event.author = "user";
    event.content.push_back(Message{"user", "Hello!"});

    session.events.push_back(event);

    // Serialize
    Json j = session;
    std::cout << j.dump(4) << '\n';

    // Deserialize
    Session loaded = j.get<Session>();

    std::cout << loaded.name << '\n';
    std::cout << std::get<Message>(loaded.events[0].content[0]).content << '\n';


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


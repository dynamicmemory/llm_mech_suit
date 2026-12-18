#include "agent.hpp"

#include <iostream>

void run_loop(Agent &agent);


int main(void) {
    std::cout << "LLM-Mech-Suit." << '\n';

    Agent agent;
    run_loop(agent); 

    return 0;
}

void run_loop(Agent &agent) {
    std::vector<Message> messages;
    while (true) {
        std::cout << "[User] >> ";
        std::string input;
        std::getline(std::cin, input);

        if (input == "quit")
            break;

        Message msg = {"user", input};
        messages.push_back(msg);
        AgentResult result = agent.run(msg);

        if (result.error == std::nullopt) {
            std::cout << "[" << result.response.role 
                      << "] >> " << result.response.content << '\n';
        }
        else { 
            std::cout << "Agents reply was empty.\n";
        }
    }
}


#include <iostream>

#include "chat_types.hpp"
#include "agent.hpp"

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
        ModelRequest req = {messages};
        ModelResponse res = agent.run(msg);

        if (!res.contents.empty()) {
            for (auto const &msg : res.contents)
                if (auto const *m = std::get_if<Message>(&msg))
                    std::cout << "[" << m->role << "] >> " << m->content << '\n';
        }
        else { 
            std::cout << "Agents reply was empty.\n";
        }
    }
}


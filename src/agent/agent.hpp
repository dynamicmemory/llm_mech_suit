#pragma once 

#include "types.hpp"
// #include "chat_types.hpp"
#include "chat_model.hpp"

#include <vector>
#include <memory>

class Agent {
public:
    Agent();
    explicit Agent(std::unique_ptr<ChatModel> model);
    
    ModelResponse run(const Message &msg);

    void set_model(std::unique_ptr<ChatModel> model);

private:
    std::unique_ptr<ChatModel> model;
    std::vector<Message> history;
};

#pragma once 

#include "types.hpp"

struct Session;

struct RunContext {
    std::string execution_id = generate_id();
    Session &session;

    std::size_t current_step = 0;
    RunStatus status = RunStatus::RUNNING;
    Json state = Json::object();

    std::optional<Message> final_result;
    std::optional<std::string> error;

    explicit RunContext(Session &session);


    void add_event(Event event);
    void increment_step() { ++current_step; }
};

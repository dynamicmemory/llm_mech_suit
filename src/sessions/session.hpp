#pragma once 

#include <string>
#include <vector>
#include <chrono>
//#include <optional>

#include "types.hpp"
#include "uid.hpp"

struct Session {
    std::string session_id = generate_id();
    std::string name = "New conversation.";

    // TODO: Session specific agent config
    //std::optional<std::string> user_id;

    std::vector<Event> events;
    Json state = Json::object();

    std::chrono::system_clock::time_point created_at = std::chrono::system_clock::now();
    std::chrono::system_clock::time_point updated_at = std::chrono::system_clock::now();

    std::string provider;
    std::string model_id;
};

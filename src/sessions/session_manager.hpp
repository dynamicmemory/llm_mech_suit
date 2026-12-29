#pragma once 

#include "session.hpp"

#include <memory>
#include <string>
#include <unordered_map>

class SessionManager {
public: 
    Session &create();
    Session &get(const std::string &session_id);
    Session &get_or_create(const std::string &session_id);
    void save(const std::string &session_id);
    std::vector<std::string> list() const;
    void remove(const std::string &session_id);

private: 
    std::unordered_map<std::string, std::unique_ptr<Session>> sessions;
};

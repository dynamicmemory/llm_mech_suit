#include "session_manager.hpp"
#include "serialize_types.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

Session &SessionManager::create() {
    auto session = std::make_unique<Session>();
    const std::string id = session->session_id;
    auto [it, inserted] = sessions.emplace(id, std::move(session));

    if (!inserted)
        throw std::runtime_error("Session ID collision.");

    return *it->second;
}

Session &SessionManager::get(const std::string &session_id) {
    auto it = sessions.find(session_id);

    if (it == sessions.end())
        throw std::runtime_error("Session not found: " + session_id);

    return *it->second;
}

Session &SessionManager::get_or_create(const std::string &session_id) { 
    auto it = sessions.find(session_id);

    // Session exists and is loaded 
    if (it != sessions.end())
        return *it->second;

    // Session from database 
    const std::filesystem::path path = 
        std::filesystem::path("data/sessions") / (session_id + ".json");

    if (std::filesystem::exists(path)) {
        std::ifstream file(path);
        
        if (!file)
            throw std::runtime_error("Could not open session file.");

        Json j;
        file >> j;

        auto session = std::make_unique<Session>(j.get<Session>());
        auto [new_it, inserted] = sessions.emplace(session_id, std::move(session));
        return *new_it->second;
    }

    // TODO: Just call create to create a new session? 
    auto session = std::make_unique<Session>();
    session->session_id = session_id;

    auto [new_it, inserted] = sessions.emplace(session_id, std::move(session));

    return *new_it->second;
}

/* Save a session */
void SessionManager::save(const std::string &session_id) {
    Session &session = get(session_id);
    const std::filesystem::path directory = "data/sessions";
    std::filesystem::create_directories(directory);

    const auto path = directory / (session_id + ".json");
    const auto temp_path = path.string() + ".tmp";

    {
        std::ofstream file(temp_path);
        if (!file)
            throw std::runtime_error("Could not open session file.");
            
        Json j = session;
        file << j.dump(4);

        if (!file) 
            throw std::runtime_error("Could not write session file.");
    }

    std::filesystem::rename(temp_path, path);
}

std::vector<std::string> SessionManager::list() const {
    std::vector<std::string> ids; 

    for (const auto &[id, session] : sessions)
        ids.push_back(id);

    return ids;
}

#include "session_manager.hpp"
#include "serialize_types.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <unordered_set>
#include <algorithm>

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

    // Session exists and is loaded 
    if (it != sessions.end())
        return *it->second;

    // Session from database
    const auto path = std::filesystem::path("data/sessions") / (session_id + ".json");

    if (!std::filesystem::exists(path))
        throw std::runtime_error("Session not found: " + session_id);

    // Get session from 
    std::ifstream file(path);

    Json j;
    file >> j;

    auto session = std::make_unique<Session>(j.get<Session>());

    Session &ref = *session;
    sessions.emplace(session_id, std::move(session));

    return ref;
}

Session &SessionManager::get_or_create(const std::string &session_id) { 
    try {
        return get(session_id);
    }
    catch (const std::runtime_error &) {
        auto session = std::make_unique<Session>();
        session->session_id = session_id;

        auto [new_it, inserted] = sessions.emplace(session_id, std::move(session));

        if (!inserted)
            throw std::runtime_error("Session ID collision.");

        return *new_it->second;
    }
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

void SessionManager::remove(const std::string &session_id){
    const auto path = std::filesystem::path("data/sessions") / (session_id + ".json");
    const bool in_memory = sessions.contains(session_id);
    const bool on_disk = std::filesystem::remove(path);

    if (!in_memory && !on_disk)
        throw std::runtime_error("Session not found: " + session_id);

    sessions.erase(session_id);
}

std::vector<std::string> SessionManager::list() {
    std::unordered_set<std::string> ids; 

    const std::filesystem::path directory = "data/sessions";

    if (std::filesystem::exists(directory)) {
        for (const auto &entry : std::filesystem::directory_iterator(directory))
            if (entry.path().extension() == ".json")
                ids.insert(entry.path().stem().string());
    }

    for (const auto &[id, session] : sessions)
        ids.insert(id);

    // Sort list of chats from lastest updated to oldest
    std::vector<std::string> result(ids.begin(), ids.end());
    std::sort(result.begin(), result.end(), [this](const std::string &a, const std::string &b) {
        return get(a).updated_at > get(b).updated_at;
    });
    return result;
}

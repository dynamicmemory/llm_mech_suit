#pragma once

#include <type_traits>
#include <stdexcept>
#include <cstdint>
#include <chrono>
#include <string>

#include "types.hpp"
#include "session.hpp"

inline void to_json(Json& j, const Message& m) {
    j = {
        {"role", m.role},
        {"content", m.content}
    };
}

inline void from_json(const Json& j, Message& m) {
    j.at("role").get_to(m.role);
    j.at("content").get_to(m.content);
}

inline void to_json(Json& j, const ToolCall& t) {
    j = {
        {"id", t.id},
        {"name", t.name},
        {"arguments", t.arguments}
    };
}

inline void from_json(const Json& j, ToolCall& t) {
    j.at("id").get_to(t.id);
    j.at("name").get_to(t.name);
    j.at("arguments").get_to(t.arguments);
}

inline void to_json(Json& j, const ToolResult& t) {
    j = {
        {"tool_call_id", t.tool_call_id},
        {"name", t.name},
        {"status", t.status == ToolStatus::SUCCESS ? "SUCCESS" : "FAILURE"},
        {"content", t.content}
    };
}

inline void from_json(const Json& j, ToolResult& t) {
    j.at("tool_call_id").get_to(t.tool_call_id);
    j.at("name").get_to(t.name);

    std::string status;
    j.at("status").get_to(status);
    t.status = status == "SUCCESS"
        ? ToolStatus::SUCCESS
        : ToolStatus::FAILURE;

    j.at("content").get_to(t.content);
}

inline void to_json(Json& j, const ExecutionItem& item) {
    std::visit([&j](const auto& value) {
        using T = std::decay_t<decltype(value)>;

        if constexpr (std::is_same_v<T, Message>) {
            j = {{"type", "message"}, {"data", value}};
        }
        else if constexpr (std::is_same_v<T, ToolCall>) {
            j = {{"type", "tool_call"}, {"data", value}};
        }
        else if constexpr (std::is_same_v<T, ToolResult>) {
            j = {{"type", "tool_result"}, {"data", value}};
        }
    }, item);
}

inline void from_json(const Json& j, ExecutionItem& item) {
    const auto& data = j.at("data");

    const auto type = j.at("type").get<std::string>();

    if (type == "message")
        item = data.get<Message>();
    else if (type == "tool_call")
        item = data.get<ToolCall>();
    else if (type == "tool_result")
        item = data.get<ToolResult>();
    else
        throw std::runtime_error("Unknown ExecutionItem type: " + type);
}

inline void to_json(Json& j, const Event& e) {
    const auto timestamp =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            e.timestamp.time_since_epoch()
        ).count();

    j = {
        {"id", e.id},
        {"execution_id", e.execution_id},
        {"author", e.author},
        {"timestamp", timestamp},
        {"content", e.content},
        {"metadata", e.metadata}
    };
}

inline void from_json(const Json& j, Event& e) {
    j.at("id").get_to(e.id);
    j.at("execution_id").get_to(e.execution_id);
    j.at("author").get_to(e.author);

    auto timestamp = j.at("timestamp").get<std::int64_t>();

    e.timestamp = std::chrono::system_clock::time_point{
        std::chrono::milliseconds{timestamp}
    };

    j.at("content").get_to(e.content);
   
    e.metadata = j.value("metadata", Json::object());
}

inline void to_json(Json& j, const Session& s) {
    const auto to_ms = [](const auto& time) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            time.time_since_epoch()
        ).count();
    };

    j = {
        {"session_id", s.session_id},
        {"name", s.name},
        {"events", s.events},
        {"state", s.state},
        {"created_at", to_ms(s.created_at)},
        {"updated_at", to_ms(s.updated_at)},
        {"provider", s.provider},
        {"model_id", s.model_id}
    };
}

inline void from_json(const Json& j, Session& s) {
    s.session_id = j.at("session_id").get<std::string>();
    s.name = j.at("name").get<std::string>();
    s.events = j.at("events").get<std::vector<Event>>();
    s.state = j.at("state");

    const auto created = j.at("created_at").get<std::int64_t>();
    const auto updated = j.at("updated_at").get<std::int64_t>();

    s.created_at = std::chrono::system_clock::time_point{
        std::chrono::milliseconds{created}
    };

    s.updated_at = std::chrono::system_clock::time_point{
        std::chrono::milliseconds{updated}
    };

    s.provider = j.value("provider", std::string{});
    s.model_id = j.value("model_id", std::string{});
}

#pragma once 

#include "uid.hpp"

#include <string>
#include <vector>
#include <optional>
#include <variant>
#include <chrono>
#include <cstddef>
#include <utility>
#include <nlohmann/json.hpp>

struct BaseTool;

using Json = nlohmann::json;

enum class ToolStatus { SUCCESS, FAILURE };


/* 
 Params:
 str - role, 
 str - content 
*/
struct Message {
    std::string role;
    std::string content;
};

/* 
 Params:
 str - id,
 str - name, 
 Json - arguments
*/
struct ToolCall {
    std::string id;
    std::string name;
    Json arguments;
};

/* 
 Params:
 str - tool_call_id,
 str - name,
 ToolStatus - status,
 vector(Json) - content
*/
struct ToolResult {
    std::string tool_call_id;
    std::string name;
    ToolStatus status;
    std::vector<Json> content;
};

using ExecutionItem = std::variant<Message, ToolCall, ToolResult>;

// MODEL RELATED TYPES
/* 
 Params:
 vector(chatmessage) - messages 
*/
struct ModelRequest {
    std::vector<std::string> instructions;
    std::vector<ExecutionItem> contents;
    std::vector<BaseTool*> tools;
    std::optional<std::string> tool_choice;
};

/* 
 Params:
 vector(PayloadItem) - content,
 optional(str) - error
*/
struct ModelResponse {
    std::vector<ExecutionItem> contents;
    std::optional<std::string> error_msg;
};

// RUN RELATED TYPES

enum class RunStatus{ RUNNING, FINISHED, FAILED };

struct Event {
    std::string id = generate_id();
    std::string author;
    std::chrono::system_clock::time_point timestamp;
    std::vector<ExecutionItem> content;
};

struct RunContext {
    std::string execution_id = generate_id();
    std::vector<Event> events;
    std::size_t current_step = 0;
    RunStatus status = RunStatus::RUNNING;
    Json state = Json::object();
    std::optional<Message> final_result;
    std::optional<std::string> error;

    void add_event(Event event) { events.push_back(std::move(event)); }
    void increment_step() { ++current_step; }
};

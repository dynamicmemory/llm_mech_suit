#pragma once 

#include <string>
#include <vector>
#include <optional>
#include <variant>
#include <nlohmann/json.hpp>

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

using PayloadItem = std::variant<Message, ToolCall, ToolResult>;

// MODEL RELATED TYPES
/* 
 Params:
 vector(chatmessage) - messages 
*/
struct ModelRequest {
    std::vector<PayloadItem> contents;
};

/* 
 Params:
 vector(PayloadItem) - content,
 optional(str) - error
*/
struct ModelResponse {
    std::vector<PayloadItem> contents;
    std::optional<std::string> error;
};

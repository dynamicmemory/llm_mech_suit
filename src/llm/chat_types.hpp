#pragma once 

#include <string>
#include <vector>
#include <optional>

enum class chat_error { FAILURE, SUCCESS };

/* 
 Params:
 str - role, 
 str - content 
*/
struct ChatMessage {
    std::string role;
    std::string content;
};

/* 
 Params:
 vector(chatmessage) - messages 
*/
struct ChatRequest {
    std::vector<ChatMessage> messages;
};

/* 
 Params:
 vector(chatmessage) - content,
 optional(str) - error
*/
struct ChatResponse {
    std::vector<ChatMessage> contents;
    std::optional<std::string> error;
};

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
struct Message {
    std::string role;
    std::string content;
};

/* 
 Params:
 vector(chatmessage) - messages 
*/
struct ModelRequest {
    std::vector<Message> contents;
};

/* 
 Params:
 vector(chatmessage) - content,
 optional(str) - error
*/
struct ModelResponse {
    std::vector<Message> contents;
    std::optional<std::string> error;
};

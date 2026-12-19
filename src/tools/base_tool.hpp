#pragma once 

#include "types.hpp"

#include <string>
#include <utility>

class BaseTool {
public:
    BaseTool(std::string name, std::string description, Json definition) :
            name(std::move(name)), 
            description(std::move(description)), 
            definition(std::move(definition)) {}

    virtual ~BaseTool() = default;

    virtual ToolResult execute(const Json &arguments) = 0;

    const std::string &tool_name() const { return name; }
    const std::string &tool_description() const { return description; }
    const Json &tool_definition() const { return definition; }

private: 
    std::string name;
    std::string description;
    Json definition;
};

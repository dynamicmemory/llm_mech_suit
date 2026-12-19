#pragma once 

#include "base_tool.hpp"

class CalculatorTool : public BaseTool {
public:
    CalculatorTool();

    ToolResult execute(const Json &arguments) override;
};

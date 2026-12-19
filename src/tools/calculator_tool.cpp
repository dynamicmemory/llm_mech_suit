#include "calculator_tool.hpp"

CalculatorTool::CalculatorTool() : BaseTool(
        "calculator_tool", 
        "Performs basic arithetic on two numbers.",
        {
            {"type", "object"},
            {"properties", {
                {"operation", {{"type", "string"}, {"enum", {"add", "subtract", "multiply", "divide"}}}},
                {"a", {{"type", "number"}}},
                {"b", {{"type", "number"}}}
            }},
            {"required", {"operation", "a", "b"}}
        }
    ) {}

ToolResult CalculatorTool::execute(const Json &arguments) {
    ToolResult result;
    result.tool_call_id = "";
    result.name = tool_name();

    try {
        const std::string operation = arguments.at("operation");
        const double a = arguments.at("a");
        const double b = arguments.at("b");

        double value;

        if (operation == "add")
            value = a + b;
        else if (operation == "subtract")
            value = a - b;
        else if (operation == "multiply")
            value = a * b;
        else if (operation == "divide") {
            if (b == 0.0)
                throw std::runtime_error("Division by zero.");

            value = a / b;
        }
        else {
            throw std::runtime_error("Unknown operation.");
        }

        result.status = ToolStatus::SUCCESS;
        result.content.push_back(value);
    }
    catch (const std::exception& e) {
        result.status = ToolStatus::FAILURE;
        result.content.push_back(e.what());
    }

    return result;
}

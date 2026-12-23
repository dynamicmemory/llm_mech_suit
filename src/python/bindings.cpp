#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "agent.hpp"
#include "calculator_tool.hpp"

namespace py = pybind11;

PYBIND11_MODULE(smith, m) {
    m.doc() = "Python interface to Smith";

    py::class_<AgentResult>(m, "AgentResult")
        .def_readonly("response", &AgentResult::response)
        .def_readonly("status", &AgentResult::status)
        .def_readonly("error", &AgentResult::error);

    py::class_<Message>(m, "Message")
        .def_readonly("role", &Message::role)
        .def_readonly("content", &Message::content);

    py::enum_<AgentStatus>(m, "AgentStatus")
        .value("RUNNING", AgentStatus::RUNNING)
        .value("FINISHED", AgentStatus::FINISHED)
        .value("FAILED", AgentStatus::FAILED);

    py::class_<Agent>(m, "Agent")
        .def(py::init<>([]() {
            AgentConfig config;
            config.tools.push_back(
                std::make_unique<CalculatorTool>()
            );
            return std::make_unique<Agent>(std::move(config));
        }))

        .def("run_text", [](Agent &agent, const std::string &text) {
            Message message{"user", text};
            return agent.run(message);
        });
}

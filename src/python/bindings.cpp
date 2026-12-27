#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "agent.hpp"
#include "session.hpp"
#include "calculator_tool.hpp"

namespace py = pybind11;

PYBIND11_MODULE(smith, m) {
    m.doc() = "Python interface to Smith";

    py::class_<AgentResult>(m, "AgentResult")
        .def_property_readonly("response", [](const AgentResult &result) {
            return result.context.final_result.value_or(Message{});
                })
        .def_property_readonly("status", [](const AgentResult &result) {
            return result.context.status;
        })
        .def_property_readonly("error", [](AgentResult &result) {
            return result.context.error;
        });

    py::class_<Message>(m, "Message")
        .def_readonly("role", &Message::role)
        .def_readonly("content", &Message::content);

    py::class_<Session>(m, "Session")
        .def(py::init<>());

    py::enum_<RunStatus>(m, "AgentStatus")
        .value("RUNNING", RunStatus::RUNNING)
        .value("FINISHED", RunStatus::FINISHED)
        .value("FAILED", RunStatus::FAILED);

    py::class_<Agent>(m, "Agent")
        .def(py::init<>([]() {
            AgentConfig config;
            config.tools.push_back(
                std::make_unique<CalculatorTool>()
            );
            return std::make_unique<Agent>(std::move(config));
        }))
        .def("run_text", [](Agent &agent, Session &session,
                            const std::string &text) {
            Message message{"user", text};
            // RunContext context;
            return agent.run(message, session);
        });
}

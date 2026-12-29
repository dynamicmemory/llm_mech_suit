#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "session_manager.hpp"
#include "session.hpp"
#include "agent.hpp"
#include "calculator_tool.hpp"

namespace py = pybind11;

PYBIND11_MODULE(smith, m) {
    m.doc() = "Python interface to Smith";

    // AGENTRESULT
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

    // MESSAGE
    py::class_<Message>(m, "Message")
        .def_readonly("role", &Message::role)
        .def_readonly("content", &Message::content);

    // SESSION
    py::class_<Session>(m, "Session")
        .def_readwrite("session_id", &Session::session_id)
        .def_readwrite("name", &Session::name)
        .def("get_messages", [](const Session &session) {
            std::vector<std::pair<std::string, std::string>> messages;

            for (const Event &event : session.events) 
                for (const ExecutionItem &item : event.content) 
                    if (const auto *message = std::get_if<Message>(&item))
                        if (message->role == "user" || message->role == "assistant")
                            messages.emplace_back(message->role, message->content);

            return messages;
        });

    // SESSION MANAGER
    py::class_<SessionManager>(m, "SessionManager")
        .def(py::init<>())

        .def("create", &SessionManager::create, 
                py::return_value_policy::reference_internal)
        .def("get", &SessionManager::get, 
                py::return_value_policy::reference_internal)
        .def("get_or_create", &SessionManager::get_or_create, 
                py::return_value_policy::reference)
        .def("save", &SessionManager::save)
        .def("remove", &SessionManager::remove)
        .def("list", &SessionManager::list);

    py::enum_<RunStatus>(m, "AgentStatus")
        .value("RUNNING", RunStatus::RUNNING)
        .value("FINISHED", RunStatus::FINISHED)
        .value("FAILED", RunStatus::FAILED);

    // AGENT
    py::class_<Agent>(m, "Agent")
        .def(py::init<>([]() {
            AgentConfig config;
            config.tools.push_back(
                std::make_unique<CalculatorTool>()
            );
            return std::make_unique<Agent>(std::move(config));
        }))
        .def("run_text", [](Agent &agent, Session &session, const std::string &text) {
            Message message{"user", text};
            return agent.run(message, session);
        });
}

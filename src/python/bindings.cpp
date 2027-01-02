#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl/filesystem.h>

#include "session_manager.hpp"
#include "session.hpp"
#include "agent.hpp"
#include "agent_runner.hpp"
#include "calculator_tool.hpp"

#include "provider.hpp"
#include "model_info.hpp"
#include "provider_manager.hpp"

namespace py = pybind11;

PYBIND11_MODULE(smith, m) {
    m.doc() = "Python interface to Smith";

    // AGENT RESULT
    py::class_<AgentResult>(m, "AgentResult")
        .def_property_readonly("response", [](const AgentResult &result) {
            return result.context.final_result.value_or(Message{});
        })
        .def_property_readonly("status", [](const AgentResult &result) {
            return result.context.status;
        })
        .def_property_readonly("error", [](const AgentResult &result) {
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
        .def_readwrite("provider", &Session::provider)
        .def_readwrite("model_id", &Session::model_id)
        .def("get_messages", [](const Session &session) {
            py::list messages;

            for (const Event &event : session.events) {
            for (const ExecutionItem &item : event.content) {
            if (const auto *message = std::get_if<Message>(&item)) {
            if (message->role != "user" && message->role != "assistant")
            continue;

            py::dict entry;
            entry["role"] = message->role;
            entry["content"] = message->content;
            entry["metadata"] =
            py::module_::import("json").attr("loads")(
                    event.metadata.dump()
                    );

            messages.append(entry);
            }
            }
            }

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

    // AGENT STATUS
    py::enum_<RunStatus>(m, "AgentStatus")
        .value("RUNNING", RunStatus::RUNNING)
        .value("FINISHED", RunStatus::FINISHED)
        .value("FAILED", RunStatus::FAILED);

    // AGENT
    py::class_<Agent>(m, "Agent")
        .def(py::init<>([]() {
                    AgentConfig config;
                    config.tools.push_back(std::make_unique<CalculatorTool>());
                    return std::make_unique<Agent>(std::move(config));
                    }))
    .def("run_text", [](Agent &agent, Session &session, const std::string &text) {
            Message message{"user", text};
            return agent.run(message, session);
            });

    // MODEL INFO
    py::class_<ModelInfo>(m, "ModelInfo")
        .def_readonly("provider", &ModelInfo::provider)
        .def_readonly("id", &ModelInfo::id)
        .def_readonly("display_name", &ModelInfo::display_name);

    // PROVIDER CONFIG
    py::class_<ProviderConfig>(m, "ProviderConfig")
        .def(py::init<>())
        .def_readwrite("name", &ProviderConfig::name)
        .def_readwrite("enabled", &ProviderConfig::enabled)
        .def_property(
                "settings_json",
                [](const ProviderConfig &config) {
                return config.settings.dump();
                },
                [](ProviderConfig &config, const std::string &value) {
                config.settings = Json::parse(value);
                }
                );

    py::class_<ProviderManager>(m, "ProviderManager")
        .def(py::init<>())
        .def("load", &ProviderManager::load)
        .def("list_supported_providers", &ProviderManager::list_supported_providers)
        .def("list_configured_providers", &ProviderManager::list_configured_providers)
        .def("get_provider_config", &ProviderManager::get_provider_config)
        .def("connect_provider", &ProviderManager::connect_provider)
        .def("remove_provider", &ProviderManager::remove_provider)
        .def("refresh_models", &ProviderManager::refresh_models)
        .def("list_models", &ProviderManager::list_models)
        .def("create_model", &ProviderManager::create_model);

    m.def(
            "run_agent",
            &run_agent,
            py::call_guard<py::gil_scoped_release>()
         );   
}

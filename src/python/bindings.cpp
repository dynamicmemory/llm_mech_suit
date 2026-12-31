#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl/filesystem.h>

#include "session_manager.hpp"
#include "session.hpp"
#include "agent.hpp"
#include "calculator_tool.hpp"

#include "provider.hpp"
#include "model_info.hpp"
#include "provider_registry.hpp"
#include "provider_config_store.hpp"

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


    // PROVIDER CONFIG STORE
    py::class_<ProviderConfigStore>(m, "ProviderConfigStore")
        .def(py::init<std::filesystem::path>(),
             py::arg("path") = "data/config/providers.json")
        .def("load", &ProviderConfigStore::load)
        .def("save", &ProviderConfigStore::save)
        .def("add_or_update", &ProviderConfigStore::add_or_update)
        .def("get_configs", &ProviderConfigStore::get_configs);

    // PROVIDER REGISTRY
    py::class_<ProviderRegistry>(m, "ProviderRegistry")
        .def(py::init<>())
        .def("load", &ProviderRegistry::load)
        .def("list_providers", &ProviderRegistry::list_providers)
        .def("list_models", &ProviderRegistry::list_models);

}

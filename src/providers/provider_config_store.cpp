#include "provider_config_store.hpp"
#include "ollama_provider.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

ProviderConfigStore::ProviderConfigStore(std::filesystem::path path)
    :
        path(std::move(path)) {}

void ProviderConfigStore::load() {
    configs.clear();

    if (!std::filesystem::exists(path))
        return;

    std::ifstream file(path);

    if (!file)
        throw std::runtime_error("Failed to open provider configuration.");

    Json data;

    try {
        file >> data;
    }
    catch (const Json::exception &e) {
        throw std::runtime_error("Invalid provider configuration: " + std::string(e.what()));
    }

    for (const auto &item : data.at("providers")) {
        ProviderConfig config;

        config.name = item.at("name").get<std::string>();
        config.enabled = item.value("enabled", true);
        config.settings = item.value("settings", Json::object());

        configs.push_back(std::move(config));
    }
}

void ProviderConfigStore::save() const {
    std::filesystem::create_directories(path.parent_path());

    Json data;
    data["providers"] = Json::array();

    for (const auto &config : configs) 
        data["providers"].push_back({
                {"name", config.name},
                {"enabled", config.enabled},
                {"settings", config.settings}
        });

    const auto temp_path = path.string() + ".tmp";
    {
        std::ofstream file(temp_path);
        if (!file)
            throw std::runtime_error("Failed to create provider configureation.");

        file << data.dump(4);

        if (!file)
            throw std::runtime_error("Failed to write provider configuration.");
    }

    std::filesystem::rename(temp_path, path);
}

void ProviderConfigStore::add_or_update(const ProviderConfig &config) {
    for (auto &existing :configs) 
        if (existing.name == config.name) {
            existing = config;
            return;
        }

    configs.push_back(config);
}

const std::vector<ProviderConfig> &ProviderConfigStore::get_configs() const {
    return configs;
}

/* Creates provider objects depending on the users config*/
// std::unique_ptr<Provider> ProviderConfigStore::create_provider(const ProviderConfig &config) {
std::unique_ptr<Provider> create_provider(const ProviderConfig &config) {
    if (config.name == "ollama") { 
        const std::string endpoint = config.settings.value("endpoint", 
                                                           "http://localhost:11434/");
        return std::make_unique<OllamaProvider>(endpoint);
    }
    throw std::runtime_error("Unsupported provider: " + config.name);
}



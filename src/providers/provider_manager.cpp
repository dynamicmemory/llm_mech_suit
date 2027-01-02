#include "provider_manager.hpp"

#include <stdexcept>
#include <utility>

#include <iostream>
ProviderManager::ProviderManager() = default;

void ProviderManager::load() {
    config_store.load();

    for (const auto &config : config_store.get_configs()) {
        if (!config.enabled)
            continue;

        try {
            auto provider = catalog.create_provider(config.name, config.settings);
            std::cout << "Provider: " << config.name << '\n';
            std::cout << "Connection: " << provider->test_connection() << '\n';
            if (provider->test_connection())
                registry.register_provider(std::move(provider));
        }
        catch (const std::exception &e) {
            std::cerr << "Failed to load " << config.name
                << ": " << e.what() << '\n';  
        }
    }
    refresh_models();
}

/* Implements providers supported */
std::vector<std::string> ProviderManager::list_supported_providers() const {
    return catalog.list_supported_providers();
}


/* Reads configured providers from the providers.json file */
std::vector<ProviderConfig> ProviderManager::list_configured_providers() const {
    return config_store.get_configs();
}


/* Gets the providers saved settings when opening that providers form */
ProviderConfig ProviderManager::get_provider_config(const std::string &name) const {
    for (const auto &config : config_store.get_configs())
        if (config.name == name)
            return config;

    ProviderConfig config;
    config.name = name;
    config.enabled = true;
    config.settings = catalog.default_settings(name);

    return config;
}


/* Constructs the provider, test its connection, persist and replace its config and instance*/
void ProviderManager::connect_provider(const ProviderConfig &config) {
    auto provider = catalog.create_provider(config.name, config.settings);

    if (!provider->test_connection())
        throw std::runtime_error("Provider connection failed: " + config.name);

    config_store.add_or_update(config);
    config_store.save();
    
    registry.remove_provider(config.name);
    registry.register_provider(std::move(provider));
    refresh_models();
}


/* Removes the provider from the providers.json file and from current instances */
void ProviderManager::remove_provider(const std::string &name) {
    config_store.remove(name);
    config_store.save();
    registry.remove_provider(name);
    refresh_models();
}

void ProviderManager::refresh_models() {
    auto updated_models = registry.list_models();
    models = std::move(updated_models);
}

std::vector<ModelInfo> ProviderManager::list_models() const {
    return models;
}

std::unique_ptr<ChatModel> ProviderManager::create_model(const std::string &provider,
                                                         const std::string &model_id) {
    Provider *instance = registry.get_provider(provider);

    if (!instance)
        throw std::runtime_error("Provider not connected: " + provider);

    return instance->create_model(model_id);
}

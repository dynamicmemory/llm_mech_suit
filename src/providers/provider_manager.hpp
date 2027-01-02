/* Specifically built to combined all low level provider apis into a set 
 * of simple functions for the frontend to use 
 */
#pragma once 

#include "provider_catalog.hpp"
#include "provider_config_store.hpp"
#include "provider_registry.hpp"

#include <string>
#include <vector>

class ProviderManager {
public: 
    ProviderManager();

    void load();

    // Provider info
    std::vector<std::string> list_supported_providers() const;
    std::vector<ProviderConfig> list_configured_providers() const;
    ProviderConfig get_provider_config(const std::string &name) const;

    // Provider management
    void connect_provider(const ProviderConfig &config);
    void remove_provider(const std::string &name);

    // Model discovery
    void refresh_models();
    std::vector<ModelInfo> list_models() const;

    std::unique_ptr<ChatModel> create_model(const std::string &provider, 
                                            const std::string &model_id);

private: 
    ProviderCatalog catalog;
    ProviderConfigStore config_store;
    ProviderRegistry registry;

    std::vector<ModelInfo> models;
};

#include "provider_registry.hpp"

#include <stdexcept>
#include <utility>

/* Takes ownership of and stores a provider */
void ProviderRegistry::register_provider(std::unique_ptr<Provider> provider) {
    if (!provider) 
        throw std::invalid_argument("Cannot register a null povider.");

    const std::string provider_name = provider->name();

    if (providers.contains(provider_name))
        throw std::runtime_error("Provider already registered: " + provider_name);

    providers.emplace(provider_name, std::move(provider));
}

/* Finds an active provider by name */
Provider *ProviderRegistry::get_provider(const std::string &name) {
    auto it = providers.find(name);

    if (it == providers.end())
        return nullptr;

    return it->second.get();
}

/* Lists currently registered providers */
std::vector<std::string> ProviderRegistry::list_providers() const {
    std::vector<std::string> names;

    for (const auto &[name, provider] : providers) 
        names.push_back(name);

    return names;
}

/* Asks registered providers for their models */
std::vector<ModelInfo> ProviderRegistry::list_models() {
    std::vector<ModelInfo> models;

    for (const auto &[name, provider] : providers) {
        auto provider_models = provider->list_models();

        models.insert(models.end(), provider_models.begin(), provider_models.end());
    }
    return models;
}

void ProviderRegistry::remove_provider(const std::string &name) {
    providers.erase(name);
}

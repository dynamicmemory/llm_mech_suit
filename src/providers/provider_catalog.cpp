#include "provider_catalog.hpp"
#include "ollama_provider.hpp"

#include <stdexcept>

std::vector<std::string> ProviderCatalog::list_supported_providers() const {
    return {"ollama"};
}

std::unique_ptr<Provider> ProviderCatalog::create_provider(const std::string &name,
                                                           const Json &settings) const {
    if (name == "ollama") {
        const std::string endpoint = settings.value("endpoint", "http://localhost:11434/");
        return std::make_unique<OllamaProvider>(endpoint);
    }
    throw std::runtime_error("unsupported provider: " + name);
}

/* Provides the default settings for a supported provider */
Json ProviderCatalog::default_settings(const std::string &name) const {
    if (name == "ollama") 
        return { {"endpoint", "http://localhost:11434/"} };

    throw std::runtime_error("unsupported provider: " + name);
}

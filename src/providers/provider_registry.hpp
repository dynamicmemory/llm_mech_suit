#pragma once 

#include "provider.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class ProviderConfigStore;

class ProviderRegistry {
public: 
    void register_provider(std::unique_ptr<Provider> provider);
    Provider *get_provider(const std::string &name);
    std::vector<std::string> list_providers() const;
    std::vector<ModelInfo> list_models();
    // void load(const ProviderConfigStore &config_store);
    void remove_provider(const std::string &name);

private:
    std::unordered_map<std::string , std::unique_ptr<Provider>> providers;
};

#pragma once 

#include "types.hpp"
#include "provider.hpp"

#include <filesystem>
#include <vector>
#include <string>

struct ProviderConfig {
    std::string name;
    bool enabled = true;
    Json settings = Json::object();
};


class ProviderConfigStore {
public:
    explicit ProviderConfigStore(std::filesystem::path path="data/config/providers.json");

    void load();
    void save() const;

    void add_or_update(const ProviderConfig &config);

    const std::vector<ProviderConfig> &get_configs() const;

private:
    std::filesystem::path path;
    std::vector<ProviderConfig> configs;
};
std::unique_ptr<Provider> create_provider(const ProviderConfig &config);


#pragma once 

#include "types.hpp"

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
    void remove(const std::string &name);

    const std::vector<ProviderConfig> &get_configs() const;

private:
    std::filesystem::path path;
    std::vector<ProviderConfig> configs;
};

#pragma once 

#include "provider.hpp"
#include "types.hpp"

#include <memory>
#include <string>
#include <vector>

class ProviderCatalog {
public:
    std::vector<std::string> list_supported_providers() const;

    std::unique_ptr<Provider> create_provider(const std::string &name, 
                                              const Json &settings) const;
    Json default_settings(const std::string &name) const;
};

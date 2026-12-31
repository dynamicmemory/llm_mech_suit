#include "ollama_provider.hpp"
#include "ollama_chat_model.hpp"

#include "types.hpp"

#include <stdexcept>
#include <memory>
#include <string>
#include <utility>
#include <curl/curl.h>

OllamaProvider::OllamaProvider(std::string endpoint) : endpoint(std::move(endpoint)) {}

std::string OllamaProvider::name() const {
    return "ollama";
}

/* Helper for testing a connection to ollama*/
static size_t write_callback(char *data, size_t size, size_t nmemb, void *user_data) {
    const size_t bytes = size * nmemb;
    auto *response = static_cast<std::string*>(user_data);
    response->append(data, bytes);
    return bytes;
}

/* Helper for testing a connection to ollama*/
static std::string http_get(const std::string &url) {
    using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

    CurlHandle curl(curl_easy_init(), curl_easy_cleanup);

    if (!curl)
        throw std::runtime_error("Failed to initialise CURL.");

    std::string response;

    auto set_option = [&](CURLoption option, auto value) {
        CURLcode result = curl_easy_setopt(curl.get(), option, value);

        if (result != CURLE_OK)
            throw std::runtime_error(curl_easy_strerror(result));
    };

    set_option(CURLOPT_URL, url.c_str());
    set_option(CURLOPT_WRITEFUNCTION, write_callback);
    set_option(CURLOPT_WRITEDATA, &response);
    set_option(CURLOPT_TIMEOUT, 10L);

    CURLcode result = curl_easy_perform(curl.get());

    if (result != CURLE_OK)
        throw std::runtime_error(curl_easy_strerror(result));

    long status_code = 0;
    CURLcode info_result = curl_easy_getinfo(
            curl.get(),
            CURLINFO_RESPONSE_CODE,
            &status_code
            );

    if (info_result != CURLE_OK)
        throw std::runtime_error(curl_easy_strerror(info_result));

    if (status_code < 200 || status_code >= 300)
        throw std::runtime_error(
                "Ollama returned HTTP " + std::to_string(status_code)
                );

    return response;
}

bool OllamaProvider::test_connection() {
    try {
        http_get(endpoint + "api/tags");
        return true;
    }
    catch (const std::exception &) {
        return false;
    }
}

std::vector<ModelInfo> OllamaProvider::list_models() {
    Json response = Json ::parse(http_get(endpoint + "api/tags"));
    std::vector<ModelInfo> models;

    for (const auto &model : response.at("models")) {
        const std::string id = model.at("name").get<std::string>();

        models.push_back({
                .provider = name(),
                .id = id,
                .display_name = id
                });
    }
    return models;
}

std::unique_ptr<ChatModel> OllamaProvider::create_model(const std::string &model_id) {
    return std::make_unique<OllamaChatModel>(model_id, endpoint);
}

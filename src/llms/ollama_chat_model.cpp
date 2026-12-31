#include "ollama_chat_model.hpp"
#include "base_tool.hpp"

#include <utility>
#include <curl/curl.h>

#include <iostream>

int OLLAMA_DEBUG = 0;

OllamaChatModel::OllamaChatModel(std::string model, std::string endpoint) 
    : 
    model(std::move(model)),
    endpoint(std::move(endpoint)) {}

static size_t write_callback(char *data, size_t size, size_t nmemb, void *user_data) {
    size_t bytes = size * nmemb;
    auto *response = static_cast<std::string*>(user_data);
    response->append(data, bytes);

    return bytes;
}

ModelResponse OllamaChatModel::generate(const ModelRequest &request) {
    try {
        Json body = build_request(request);
        if (OLLAMA_DEBUG) std::cout << body.dump(2) << '\n';

        std::string request_body = body.dump();
        std::string response_body;



        using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;
        CurlHandle curl(curl_easy_init(), curl_easy_cleanup);

        if (!curl) 
            throw std::runtime_error("Failed to initialise CURL");

        // Send/recv the HTTP request
        curl_slist *headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");

        using HeaderHandle = std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)>;
        HeaderHandle header_guard(headers, curl_slist_free_all);

        auto set_option = [&](CURLoption option, auto value) {
            CURLcode code = curl_easy_setopt(curl.get(), option, value);

            if (code != CURLE_OK)
                throw std::runtime_error(curl_easy_strerror(code));
        };

        const std::string url = endpoint + "api/chat";

        set_option(CURLOPT_URL, url.c_str());
        set_option(CURLOPT_HTTPHEADER, headers);
        set_option(CURLOPT_POSTFIELDS, request_body.c_str());
        set_option(CURLOPT_WRITEFUNCTION, write_callback);
        set_option(CURLOPT_WRITEDATA, &response_body);
        set_option(CURLOPT_TIMEOUT, 1800L);

        CURLcode result = curl_easy_perform(curl.get());

        if (result != CURLE_OK)
            throw std::runtime_error(curl_easy_strerror(result));

        long status_code = 0;

        result = curl_easy_getinfo(
            curl.get(), CURLINFO_RESPONSE_CODE, &status_code
        );

        if (result != CURLE_OK)
            throw std::runtime_error(curl_easy_strerror(result));

        if (status_code < 200 || status_code >= 300)
            throw std::runtime_error(
                "Ollama returned HTTP " + std::to_string(status_code) +
                ": " + response_body
            );

        return parse_response(Json::parse(response_body));

    }
    catch (const std::exception &e) {
        return ModelResponse {
            .contents = {},
            .error_msg = e.what(),
            // .usage_metadata = Json::object()
        };
    }
}

/* Builds the out going message to the model*/
Json OllamaChatModel::build_request(const ModelRequest &request) {
    Json body;
    
    // Configuration settings
    body["model"] = model;
    body["stream"] = false;
    body["think"] = false;
    body["messages"] = Json::array();

    // Add any system instructions to the request 
    for (auto const &item : request.instructions)
        body["messages"].push_back({ {"role", "system"}, {"content", item} });

    // Add the conversation history to the request 
    for (auto const &item : request.contents)
        std::visit([&](const auto &value) {
            using T = std::decay_t<decltype(value)>;
            
            // Add normal messages to the request
            if constexpr(std::is_same_v<T, Message>) { 
                body["messages"].push_back({
                    {"role", value.role},
                    {"content", value.content}
                });
            }
            // Add the tool calls to the request
            else if constexpr(std::is_same_v<T, ToolCall>) {
                Json tool_call = {
                    {"function", {
                        {"name", value.name}, 
                        {"arguments", value.arguments}
                    }}
                };
                
                if (!body["messages"].empty() && body["messages"].back().value("role", "") == "assistant") {
                    // TODO: Dont know if needed or what to do here???
                    auto &last_message = body["messages"].back();
                    if (!last_message.contains("tool_calls"))
                        last_message["tool_calls"] = Json::array();

                    last_message["tool_calls"].push_back(tool_call);
                }
                else {
                    body["messages"].push_back({
                        {"role", "assistant"},
                        {"content", ""},
                        {"tool_calls", Json::array({tool_call})}
                    });
                }
            }
            else if constexpr(std::is_same_v<T, ToolResult>) {
                body["messages"].push_back({
                    {"role", "tool"},
                    {"tool_name", value.name},
                    {"content", value.content.empty() ? "" : value.content.front().dump()}
                });
            }
        }, item);

    if (!request.tools.empty()) {
        body["tools"] = Json::array();

        for (const auto *tool : request.tools) 
            body["tools"].push_back({
                    {"type", "function"},
                    {"function", {
                        {"name", tool->tool_name()},
                        {"description", tool->tool_description()},
                        {"parameters", tool->tool_definition()}
                    }}
            });
    }

    if (request.tool_choice.has_value()) {
        body["tool_choice"] = *request.tool_choice;
    }

    if (OLLAMA_DEBUG) 
        std::cout << "[build_request]\n" << body.dump(4) << '\n';

    return body;
}

/* Parses the returning response from the model*/
ModelResponse OllamaChatModel::parse_response(const Json &response) {
    ModelResponse result;
    const auto &message = response.at("message");

    if (OLLAMA_DEBUG) 
        std::cout << "[parse_response]\n" << response.dump(4) << '\n';

    // Parse messages from the model
    if (message.contains("content") && !message["content"].get<std::string>().empty()) 
        result.contents.push_back(Message{
                "assistant", 
                message["content"].get<std::string>()
        });

    // Parse toolcalls from model
    if (message.contains("tool_calls")) {
        for (const auto &tool_call : message["tool_calls"])
            result.contents.push_back(
                ToolCall{
                    "", 
                    tool_call.at("function").at("name").get<std::string>(),
                    tool_call.at("function").at("arguments")
                }
            );
    }

    // TODO: Store meta data from the response like tokens, etc 

    return result;
}

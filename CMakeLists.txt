cmake_minimum_required(VERSION 3.20)
project(smith VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)

find_package(CURL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(pybind11 CONFIG REQUIRED)

add_library(smith_core SHARED
    src/utils/run_context.cpp
    src/sessions/session_manager.cpp

    src/providers/provider_manager.cpp
    src/providers/provider_catalog.cpp
    src/providers/provider_registry.cpp
    src/providers/provider_config_store.cpp
    src/providers/ollama_provider.cpp

    src/agents/agent_runner.cpp
    src/agents/agent.cpp

    src/llms/ollama_chat_model.cpp 

    src/tools/calculator_tool.cpp
)

target_include_directories(smith_core PUBLIC 
    src
    src/utils
    src/sessions
    src/providers
    src/agents
    src/llms
    src/tools
)

# Replace this with own json parser
target_link_libraries(smith_core PUBLIC 
    CURL::libcurl 
    nlohmann_json::nlohmann_json
)

target_compile_options(smith_core PRIVATE 
    -Wall -Wextra -Wpedantic
)

add_executable(smith src/main.cpp)
target_link_libraries(smith PRIVATE smith_core)

pybind11_add_module(smith_python 
    src/python/bindings.cpp
)

target_link_libraries(smith_python PRIVATE smith_core)
set_target_properties(smith_python PROPERTIES
    OUTPUT_NAME smith 
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/python"
)





# cmake_minimum_required(VERSION 3.20)
# project(smith VERSION 0.1.0 LANGUAGES CXX)
#
# set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
#
# set(CMAKE_CXX_STANDARD 20)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)
# include(CTest)
#
# find_package(CURL REQUIRED)
# find_package(nlohmann_json CONFIG REQUIRED)
#
# add_executable(smith
#     src/main.cpp
#
#     src/llm/ollama_chat_model.cpp
#
#     src/agent/agent.cpp
#
#     src/tools/calculator_tool.cpp
# )
#
# target_include_directories(smith PRIVATE 
#     src
#     src/utils
#     src/llm
#     src/agent
#     src/tools
# )
#
# # Replace this with own json parser
# target_link_libraries(smith PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)
#
# target_compile_options(smith PRIVATE -Wall -Wextra -Wpedantic)
#
#

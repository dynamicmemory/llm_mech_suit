#pragma once 

#include "agent.hpp"
#include "provider_manager.hpp"
#include "session.hpp"

#include <string> 


AgentResult run_agent(ProviderManager &provider_manager, Session &session, 
                     const std::string &message, const std::string &provider, 
                     const std::string &model_id);

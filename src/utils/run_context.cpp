#include "run_context.hpp"
#include "session.hpp"

#include <utility>

RunContext::RunContext(Session &session) : session(session) {}

void RunContext::add_event(Event event) { 
    event.execution_id = execution_id;
    session.events.push_back(std::move(event));
    session.updated_at = std::chrono::system_clock::now();
}

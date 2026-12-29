import smith

manager = smith.SessionManager()
agent = smith.Agent()

# Start conversation
session = manager.create()
session.name = "Persistence test"

session_id = session.session_id

result = agent.run_text(
    manager, session_id, "My favourite number is 42."
)
print(result.response.content)

# Simulate application restart
manager = smith.SessionManager()

# Continue existing conversation
result = agent.run_text(
    manager, session_id, "What is my favourite number?"
)
print(result.response.content)

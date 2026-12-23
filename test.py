import smith 

agent = smith.Agent()

while True:
    prompt = input("[USER] >> ")

    if prompt == "quit":
        break 

    result = agent.run_text(prompt)

    if result.error is None:
        print(f"[{result.response.role}] >> {result.response.content}")
    else:
        print(f"Error: {result.error}") 



const chatForm = document.getElementById("chat-form");
const messageInput = document.getElementById("message-input");
const messages = document.getElementById("messages");
const sendButton = document.getElementById("send-button");

chatForm.addEventListener("submit", async (event) => {
    event.preventDefault();

    const message = messageInput.value.trim();
    if (!message) return;

    addMessage("user", message);

    messageInput.value = "";
    sendButton.disabled = true;

    try {
        const response = await fetch("/chat", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify({ message })
        });

        if (!response.ok) {
            throw new Error(`HTTP error: ${response.status}`);
        }

        const data = await response.json();
        addMessage("assistant", data.response);

    }
    catch (error) {
        console.error("Chat request failed:", error);
        addMessage("assistant", "Somthing went wrong communicating with smith");
    }
    finally {
        sendButton.disabled = false;
        messageInput.focus();
    }
});


function addMessage(role, content) {
    const messageElement = document.createElement("div");

    messageElement.classList.add("message", role);
    messageElement.textContent = content;

    messages.appendChild(messageElement);
    messages.scrollTop = messages.scrollHeight;
}

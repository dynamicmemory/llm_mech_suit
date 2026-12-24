const chatForm = document.getElementById("chat-form");
const messageInput = document.getElementById("message-input");
const messages = document.getElementById("messages");
const sendButton = document.getElementById("send-button");

// Enter and shift+enter as submission and new line 
messageInput.addEventListener("keydown", (event) => {
    if (event.key === "Enter" && !event.shiftKey && !event.isComposing) {
        event.preventDefault();
        chatForm.requestSubmit();
    }
});

// Text box focus whenever typing starts
document.addEventListener("keydown", (event) => {
    if (document.activeElement === messageInput) return;
    if (event.target.closest("input, textarea, [contenteditable]")) return;
    if (event.ctrlKey || event.metaKey || event.altKey) return;

    if (event.key.length === 1) {
        event.preventDefault();
        messageInput.focus();
        messageInput.setRangeText(
            event.key, 
            messageInput.selectionStart,
            messageInput.selectionEnd,
            "end"
        );
    }
});

// Auto resizing the prompt textbox
messageInput.addEventListener("input", () => {
    messageInput.style.height = "auto";
    messageInput.style.height = `${messageInput.scrollHeight}px`;
});

chatForm.addEventListener("submit", async (event) => {
    event.preventDefault();

    const message = messageInput.value.trim();
    if (!message) return;

    addMessage("user", message);

    messageInput.value = "";
    messageInput.style.height = "auto";
    sendButton.disabled = true;

    // Adds thinking message when llm is processing input
    const thinkingMessage = addMessage("assistant", "Agent Name is thinking...");
    thinkingMessage.classList.add("thinking");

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
        thinkingMessage.innerHTML = DOMPurify.sanitize(marked.parse(data.response)); 
        thinkingMessage.classList.remove("thinking");
        requestAnimationFrame(() => {
            message.scrollTop = messages.scrollHeight;
        });
    }
    catch (error) {
        console.error("Chat request failed:", error);
        thinkingMessage.textContent = "Something went wrong communicating with Agent Name.";
    }
    finally {
        sendButton.disabled = false;
        messageInput.focus();
    }
});

function addMessage(role, content) {
    const messageElement = document.createElement("div");

    messageElement.classList.add("message", role);
    if (role === "assistant") {
        messageElement.innerHTML = DOMPurify.sanitize(marked.parse(content));
    }
    else {
        messageElement.textContent = content;
    }

    messages.appendChild(messageElement);
    messages.scrollTop = messages.scrollHeight;

    return messageElement;
}

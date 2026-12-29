const chatForm = document.getElementById("chat-form");
const messageInput = document.getElementById("message-input");
const messages = document.getElementById("messages");
const sendButton = document.getElementById("send-button");
const newChatButton = document.getElementById("new-chat-button");
const sessionList = document.getElementById("session-list");
const chatTitle = document.getElementById("chat-title");

let currentSessionId = null;
let isSending = false;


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

// Load conversation list
async function loadSessions() {
    const response = await fetch("/sessions");

    if (!response.ok) {
        throw new Error("Could not load conversations.");
    }

    const sessions = await response.json();
    sessionList.replaceChildren();

    for (const session of sessions) {
        const item = document.createElement("div");
        item.classList.add("session-item");

        if (session.session_id === currentSessionId) {
            item.classList.add("active");
        }
        item.dataset.sessionId = session.session_id;

        const name = document.createElement("span");
        name.classList.add("session-name");
        name.textContent = session.name || "New conversation";

        const actions = document.createElement("div");
        actions.classList.add("session-actions");

        const editButton = document.createElement("button");
        editButton.textContent = "✎";
        editButton.title = "Rename conversation";

        editButton.addEventListener("click", (event) => {
            event.stopPropagation();
            renameSession(session.session_id, session.name);
        });

        const deleteButton = document.createElement("button");
        deleteButton.textContent = "×";
        deleteButton.title = "Delete conversation";

        deleteButton.addEventListener("click", (event) => {
            event.stopPropagation();
            deleteSession(session.session_id);
        });

        actions.append(editButton, deleteButton);
        item.append(name, actions);

        item.addEventListener("click", () => {
            openSession(session.session_id);
        });

        sessionList.appendChild(item);
    }
}

// RENAME CHAT 
async function renameSession(sessionId, currentName) {
    const name = prompt("Conversation name:", currentName);

    if (name === null || !name.trim()) return;

    const response = await fetch(`/sessions/${sessionId}`, {
        method: "PATCH",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ name: name.trim() })
    });

    if (!response.ok) {
        alert("Could not rename conversation.");
        return;
    }

    if (sessionId === currentSessionId) {
        chatTitle.textContent = name.trim();
    }

    await loadSessions();
}

// DELETE CHAT
async function deleteSession(sessionId) {
    if (!confirm("Delete this conversation permanently?")) return;

    const response = await fetch(`/sessions/${sessionId}`, {
        method: "DELETE"
    });

    if (!response.ok) {
        alert("Could not delete conversation.");
        return;
    }

    if (sessionId === currentSessionId) {
        newChat();
    }

    await loadSessions();
}


// Create a new empty chat

function newChat() {
    if (isSending) return;

    currentSessionId = null;
    messages.replaceChildren();
    chatTitle.textContent = "New conversation";

    updateActiveSession();
    messageInput.focus();

    history.pushState({}, "", "/chat");
}


// Open an existing conversation

async function openSession(sessionId) {
    if (isSending) return;

    const response = await fetch(`/sessions/${sessionId}`);

    if (!response.ok) {
        alert("Could not load conversation.");
        return;
    }

    const session = await response.json();

    currentSessionId = session.session_id;
    chatTitle.textContent = session.name || "New conversation";

    messages.replaceChildren();

    for (const message of session.messages) {
        addMessage(message.role, message.content);
    }

    updateActiveSession();
    history.pushState({}, "", `/chat/${sessionId}`);
}


// Update sidebar selection

function updateActiveSession() {
    document.querySelectorAll(".session-item").forEach((item) => {
        item.classList.toggle(
            "active",
            item.dataset.sessionId === currentSessionId
        );
    });
}

chatForm.addEventListener("submit", async (event) => {
    event.preventDefault();

    const message = messageInput.value.trim();

    if (!message || isSending) return;

    isSending = true;
    sendButton.disabled = true;
    newChatButton.disabled = true;

    const wasNearBottom =
        messages.scrollHeight - messages.scrollTop - messages.clientHeight < 100;

    addMessage("user", message);

    messageInput.value = "";
    messageInput.style.height = "auto";

    const thinkingMessage = addMessage(
        "assistant",
        "Smith is thinking..."
    );

    thinkingMessage.classList.add("thinking");

    try {
        const endpoint = currentSessionId
            ? `/chat/${currentSessionId}`
            : "/chat";

        const response = await fetch(endpoint, {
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

        currentSessionId = data.session_id;

        thinkingMessage.innerHTML = DOMPurify.sanitize(
            marked.parse(data.response)
        );

        thinkingMessage.classList.remove("thinking");

        chatTitle.textContent = "New conversation";

        history.pushState({}, "", `/chat/${currentSessionId}`);

        await loadSessions();
        updateActiveSession();

        if (wasNearBottom) {
            messages.scrollTop = messages.scrollHeight;
        }
    }
    catch (error) {
        console.error("Chat request failed:", error);
        thinkingMessage.textContent = "Something went wrong communicating with Smith.";
        thinkingMessage.classList.remove("thinking");
    }
    finally {
        isSending = false;
        sendButton.disabled = false;
        newChatButton.disabled = false;
        messageInput.focus();
    }
});


// Render a message

function addMessage(role, content) {
    const messageElement = document.createElement("div");

    messageElement.classList.add("message", role);

    if (role === "assistant") {
        messageElement.innerHTML = DOMPurify.sanitize(marked.parse(content));
    } else {
        messageElement.textContent = content;
    }

    messages.appendChild(messageElement);

    return messageElement;
}


// New chat button

newChatButton.addEventListener("click", newChat);


// Startup

async function initialize() {
    await loadSessions();

    const match = window.location.pathname.match(/^\/chat\/([^/]+)$/);

    if (match) {
        await openSession(match[1]);
    }
}

initialize();

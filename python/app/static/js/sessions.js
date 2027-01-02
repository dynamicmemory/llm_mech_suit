export function createSessionManager({
    sessionList,
    chatTitle,
    messages,
    messageInput,
    modelSelect,
    newChatButton,
    addMessage,
    getDefaultModel,
    onSessionChange
}) {
    const conversations = new Map();
    let currentKey = createLocalKey();

    function createLocalKey() {
        return `local-${crypto.randomUUID()}`;
    }

    function createConversation(sessionId = null) {
        return {
            sessionId,
            name: "New conversation",
            draft: "",
            model: "",
            messages: []
        };
    }

    conversations.set(currentKey, createConversation());

    function getConversation(key = currentKey) {
        return conversations.get(key);
    }

    function createTitle(promptText) {
        const text = promptText.trim().replace(/\s+/g, " ");

        if (text.length <= 35)
            return text;

        const shortened = text.slice(0, 35);
        const lastSpace = shortened.lastIndexOf(" ");

        return `${shortened.slice(0, lastSpace > 0 ? lastSpace : 35)}...`;
    }

    function updateConversationName(key, name) {
        const conversation = getConversation(key);
        if (!conversation) return;

        conversation.name = name;

        const item = [...sessionList.children].find(child =>
            child.dataset.key === key ||
            (conversation.sessionId &&
                child.dataset.sessionId === conversation.sessionId)
        );

        item?.querySelector(".session-name")?.replaceChildren(name);

        if (currentKey === key)
            chatTitle.textContent = name;
    }

    async function persistConversationName(conversation) {
        if (!conversation.sessionId) return;

        await fetch(`/sessions/${conversation.sessionId}`, {
            method: "PATCH",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ name: conversation.name })
        });
    }

    function saveCurrentState() {
        const conversation = getConversation();
        if (!conversation) return;

        conversation.draft = messageInput.value;
        conversation.model = modelSelect.value;
    }

    function clearCurrentDraft() {
        const conversation = getConversation();
        if (conversation)
            conversation.draft = "";
    }

    function renderConversation() {
        const conversation = getConversation();
        if (!conversation) return;

        messages.replaceChildren();

        for (const message of conversation.messages) {
            const element = addMessage(message.role, message.content, message.model);

            if (message.thinking)
                element.classList.add("thinking");
        }

        messageInput.value = conversation.draft;
        messageInput.style.height = "auto";
        messageInput.style.height = `${messageInput.scrollHeight}px`;

        if (conversation.model)
            modelSelect.value = conversation.model;
        modelSelect.dispatchEvent(new Event("change"));

        chatTitle.textContent = conversation.name;

        updateActiveSession();
        onSessionChange?.();
    }

    function promoteConversation(key) {
        const conversation = getConversation(key);
        if (!conversation) return;

        let item = [...sessionList.children].find(child =>
            child.dataset.key === key ||
            (conversation.sessionId &&
                child.dataset.sessionId === conversation.sessionId)
        );

        if (!item) {
            item = document.createElement("div");
            item.classList.add("session-item");
            item.dataset.key = key;

            const name = document.createElement("span");
            name.classList.add("session-name");
            name.textContent = conversation.name;

            item.appendChild(name);

            item.addEventListener("click", () => {
                openLocalConversation(key);
            });
        }

        sessionList.prepend(item);
        updateActiveSession();
    }

    function appendMessage(key, role, content, thinking = false) {
        const conversation = getConversation(key);
        if (!conversation) return null;

        const message = { role, content, thinking };
        conversation.messages.push(message);

        if (role === "user") {
            const firstUserMessage = conversation.messages.filter(
                message => message.role === "user"
            ).length === 1;

            if (firstUserMessage)
                updateConversationName(key, createTitle(content));

            promoteConversation(key);
        }

        if (key === currentKey) {
            const element = addMessage(role, content);

            if (thinking)
                element.classList.add("thinking");
        }

        return message;
    }

    function updateMessage(key, message, content, model = null) {
        const conversation = getConversation(key);
        if (!conversation || !message) return;

        message.content = content;
        message.thinking = false;
        message.model = model;

        if (key === currentKey)
            renderConversation();
    }

    function saveDraft() {
        const conversation = getConversation();
        if (conversation)
            conversation.draft = messageInput.value;
    }

    function saveModel() {
        const conversation = getConversation();

        if (conversation && modelSelect.value)
            conversation.model = modelSelect.value;
    }

    function ensureCurrentModel(defaultModel) {
        const conversation = getConversation();
        if (!conversation) return;

        if (!conversation.model)
            conversation.model = defaultModel;

        modelSelect.value = conversation.model;
    }

    async function loadSessions() {
        const response = await fetch("/sessions");

        if (!response.ok)
            throw new Error("Could not load conversations.");

        const sessions = await response.json();
        sessionList.replaceChildren();

        for (const session of sessions) {
            const item = document.createElement("div");
            item.classList.add("session-item");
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

        updateActiveSession();
    }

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

        for (const conversation of new Set(conversations.values())) {
            if (conversation.sessionId === sessionId)
                conversation.name = name.trim();
        }

        if (getConversation()?.sessionId === sessionId)
            chatTitle.textContent = name.trim();

        await loadSessions();
    }

    async function deleteSession(sessionId) {
        if (!confirm("Delete this conversation permanently?")) return;

        const wasActive = getConversation()?.sessionId === sessionId;

        const response = await fetch(`/sessions/${sessionId}`, {
            method: "DELETE"
        });

        if (!response.ok) {
            alert("Could not delete conversation.");
            return;
        }

        for (const [key, conversation] of conversations) {
            if (conversation.sessionId === sessionId)
                conversations.delete(key);
        }

        if (wasActive)
            newChat();

        await loadSessions();
    }

    function openLocalConversation(key) {
        if (currentKey === key) return;

        saveCurrentState();
        currentKey = key;

        renderConversation();
        history.pushState({}, "", "/chat");
    }

    function newChat() {
        saveCurrentState();

        currentKey = createLocalKey();
        conversations.set(currentKey, createConversation());

        renderConversation();
        messageInput.focus();

        history.pushState({}, "", "/chat");
    }

    async function openSession(sessionId) {
        if (getConversation()?.sessionId === sessionId) return;

        saveCurrentState();

        let conversation = getConversation(sessionId);

        if (!conversation) {
            const response = await fetch(`/sessions/${sessionId}`);

            if (!response.ok) {
                alert("Could not load conversation.");
                return;
            }

            const session = await response.json();

            conversation = {
                sessionId: session.session_id,
                name: session.name || "New conversation",
                draft: "",
                model: session.provider && session.model_id ? 
                JSON.stringify({ 
                    provider: session.provider, 
                    id: session.model_id }) : getDefaultModel(),
                messages: session.messages.map(message => ({
                    role: message.role,
                    content: message.content,
                    thinking: false,
                    model: message.metadata?.provider && message.metadata?.model_id
                    ? {
                        provider: message.metadata.provider,
                        model_id: message.metadata.model_id
                    }
                    : null
                }))
            };

            conversations.set(sessionId, conversation);
        }

        currentKey = sessionId;

        renderConversation();
        history.pushState({}, "", `/chat/${sessionId}`);
    }

    function bindSessionId(key, sessionId) {
        const conversation = getConversation(key);
        if (!conversation) return;

        conversation.sessionId = sessionId;
        conversations.set(sessionId, conversation);

        if (currentKey === key) {
            history.pushState({}, "", `/chat/${sessionId}`);
            updateActiveSession();
        }

        persistConversationName(conversation);
    }

    function updateActiveSession() {
        const conversation = getConversation();

        document.querySelectorAll(".session-item").forEach(item => {
            item.classList.toggle(
                "active",
                item.dataset.key === currentKey ||
                (conversation?.sessionId &&
                    item.dataset.sessionId === conversation.sessionId)
            );
        });
    }

    messageInput.addEventListener("input", saveDraft);
    modelSelect.addEventListener("change", saveModel);
    newChatButton.addEventListener("click", newChat);

    return {
        loadSessions,
        newChat,
        openSession,
        updateActiveSession,
        getCurrentKey: () => currentKey,
        getSessionId: (key) => getConversation(key)?.sessionId ?? null,
        getCurrentModel: () => getConversation()?.model ?? "",
        appendMessage,
        updateMessage,
        bindSessionId,
        ensureCurrentModel,
        clearCurrentDraft
    };
}

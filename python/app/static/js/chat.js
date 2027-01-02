export function createChatController({
    chatForm,
    messageInput,
    messages,
    sendButton,
    modelSelect,
    sessionManager
}) {
    let modelsAvailable = false;
    const busyConversations = new Set();
    const currentModelLabel = document.getElementById("current-model");

    function updateModelLabel() {
        const selectedModel =
            modelSelect.value ||
            sessionManager.getCurrentModel() ||
            getDefaultModel();

        const option = [...modelSelect.options]
            .find(option => option.value === selectedModel);

        if (currentModelLabel) {
            currentModelLabel.textContent =
                option?.textContent ?? "No model";
        }
    }


    modelSelect.addEventListener("change", updateModelLabel);

    function getDefaultModel() {
        return [...modelSelect.options].find(option => option.value)?.value ?? "";
    }

    function updateControls() {
        const key = sessionManager.getCurrentKey();
        sendButton.disabled =
            !modelsAvailable || busyConversations.has(key);
        modelSelect.disabled = !modelsAvailable;
    }

    async function loadModels() {
        try {
            const response = await fetch("/models");
            if (!response.ok)
                throw new Error("Failed to load models");

            const models = await response.json();
            modelSelect.replaceChildren();

            if (models.length === 0) {
                const option = document.createElement("option");
                option.value = "";
                option.textContent = "Add a provider to get started";
                modelSelect.appendChild(option);
                modelsAvailable = false;
                updateControls();
                return;
            }

            const placeholder = document.createElement("option");
            placeholder.value = "";
            placeholder.textContent = "Select Model";
            placeholder.selected = true;
            modelSelect.appendChild(placeholder);

            for (const model of models) {
                const option = document.createElement("option");
                option.value = JSON.stringify({
                    provider: model.provider,
                    id: model.id
                });
                option.textContent =
                    `${model.display_name} (${model.provider})`;
                modelSelect.appendChild(option);
            }

            modelsAvailable = true;
            updateModelLabel();
            updateControls();
        }
        catch (error) {
            console.error("Failed to load models:", error);
            modelSelect.replaceChildren();

            const option = document.createElement("option");
            option.value = "";
            option.textContent = "Unable to load models";
            modelSelect.appendChild(option);

            modelsAvailable = false;
            updateControls();
        }
    }

    messageInput.addEventListener("keydown", (event) => {
        if (event.key === "Enter" && !event.shiftKey && !event.isComposing) {
            event.preventDefault();
            chatForm.requestSubmit();
        }
    });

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

    messageInput.addEventListener("input", () => {
        messageInput.style.height = "auto";
        messageInput.style.height = `${messageInput.scrollHeight}px`;
    });

    function addMessage(role, content, model = null) {
        const element = document.createElement("div");
        element.classList.add("message", role);

        if (role === "assistant") {
            element.innerHTML = DOMPurify.sanitize(marked.parse(content));

            if (model?.provider && model?.model_id) {
                const label = document.createElement("div");
                label.classList.add("message-model");
                label.textContent = `${model.model_id} · (${model.provider})`;
                element.appendChild(label);
            }
        } else {
            element.textContent = content;
        }

        messages.appendChild(element);
        return element;
    }


    chatForm.addEventListener("submit", async (event) => {
        event.preventDefault();

        const message = messageInput.value.trim();
        const key = sessionManager.getCurrentKey();

        if (!message || busyConversations.has(key)) return;

        if (!modelsAvailable) {
            alert("No models available. Add and configure a provider first.");
            return;
        }

        const selectedModel = JSON.parse(
            modelSelect.value ||
            sessionManager.getCurrentModel() ||
            getDefaultModel()
        ); 
        updateModelLabel();

        if (!selectedModel) return;

        const sessionId = sessionManager.getSessionId(key);

        busyConversations.add(key);
        updateControls();

        const wasActive = () => sessionManager.getCurrentKey() === key;
        const wasNearBottom =
            messages.scrollHeight - messages.scrollTop - messages.clientHeight < 100;

        sessionManager.appendMessage(key, "user", message);

        const thinkingMessage = sessionManager.appendMessage(
            key,
            "assistant",
            "Smith is thinking...",
            true
        );

        sessionManager.clearCurrentDraft();
        messageInput.value = "";
        messageInput.style.height = "auto";

        try {
            const endpoint = sessionId ? `/chat/${sessionId}` : "/chat";

            const response = await fetch(endpoint, {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({
                    message,
                    provider: selectedModel.provider,
                    model_id: selectedModel.id
                })
            });

            if (!response.ok)
                throw new Error(`HTTP error: ${response.status}`);

            const data = await response.json();

            sessionManager.bindSessionId(key, data.session_id);
            sessionManager.updateMessage(key, thinkingMessage, data.response, {
                provider: selectedModel.provider,
                model_id: selectedModel.id
            });


            await sessionManager.loadSessions();

            if (wasActive() && wasNearBottom)
                messages.scrollTop = messages.scrollHeight;
        }
        catch (error) {
            console.error("Chat request failed:", error);

            sessionManager.updateMessage(
                key,
                thinkingMessage,
                "Something went wrong communicating with Smith."
            );
        }
        finally {
            busyConversations.delete(key);
            updateControls();

            if (wasActive())
                messageInput.focus();
        }
    });

    loadModels();

    return {
        addMessage,
        loadModels,
        updateControls,
        getDefaultModel
    };
}

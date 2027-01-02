import { createSessionManager } from "./sessions.js";
import { createChatController } from "./chat.js";
import { createSettingsManager } from "./settings/settings.js";

// DOM elements
const elements = {
    chatForm: document.getElementById("chat-form"),
    messageInput: document.getElementById("message-input"),
    messages: document.getElementById("messages"),
    modelSelect: document.getElementById("model-select"),
    sendButton: document.getElementById("send-button"),
    newChatButton: document.getElementById("new-chat-button"),
    sessionList: document.getElementById("session-list"),
    chatTitle: document.getElementById("chat-title"),
    sidebarTitle: document.getElementById("sidebar-title")
};


// Connect the modules
let chatController;

const sessionManager = createSessionManager({
    sessionList: elements.sessionList,
    chatTitle: elements.chatTitle,
    messages: elements.messages,
    messageInput: elements.messageInput,
    modelSelect: elements.modelSelect,
    newChatButton: elements.newChatButton,
    addMessage: (...args) => chatController.addMessage(...args),
    getDefaultModel: () => chatController?.getDefaultModel() ?? "",
    onSessionChange: () => chatController?.updateControls()
});

chatController = createChatController({
    ...elements,
    sessionManager
});

const settingsManager = createSettingsManager();

// Navigation elements
const navButtons = document.querySelectorAll(".nav-button");
const settingsButtons = document.querySelectorAll(".settings-nav-button");

const sections = {
    home: document.getElementById("home-view"),
    chat: document.getElementById("chat-view"),
    projects: document.getElementById("projects-view"),
    settings: document.getElementById("settings-view")
};

const sidebars = {
    chat: document.getElementById("chat-sidebar"),
    projects: document.getElementById("projects-sidebar"),
    settings: document.getElementById("settings-sidebar")
};

// Switch top-level section
function navigateTo(section) {
    if (!sections[section]) return;

    for (const [name, element] of Object.entries(sections)) {
        element.hidden = name !== section;
    }

    for (const button of navButtons) {
        button.classList.toggle(
            "active",
            button.dataset.section === section
        );
    }

    for (const [name, element] of Object.entries(sidebars)) {
        element.hidden = name !== section;
    }

    const sidebarTitles = {
        chat: "Conversations",
        projects: "Projects",
        settings: "Settings"
    };

    elements.sidebarTitle.textContent =
        sidebarTitles[section] || "";

    elements.newChatButton.hidden = section !== "chat";

    if (section === "chat") {
        sessionManager.updateActiveSession();
    }
}

// Top-level navigation events
navButtons.forEach((button) => {
    button.addEventListener("click", () => {
        navigateTo(button.dataset.section);
    });
});

// Home button
document.getElementById("home-button").addEventListener("click", () => {
    navigateTo("home");
});

// Settings navigation events
settingsButtons.forEach((button) => {
    button.addEventListener("click", () => {
        settingsManager.navigate(button.dataset.settingsPage);
    });
});

// Startup
async function initialize() {
    await sessionManager.loadSessions();

    const match = window.location.pathname.match(/^\/chat\/([^/]+)$/);

    if (match) {
        await sessionManager.openSession(match[1]);
    }

    navigateTo("chat");
    await settingsManager.navigate("general");
}

initialize();

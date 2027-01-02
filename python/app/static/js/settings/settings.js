import { createProviderManager } from "./providers.js";

export function createSettingsManager() {
    // Add all the setting managers
    const providerManager = createProviderManager();

    // Settings navigator
    async function navigate(page) {
        const pages = {
            general: document.getElementById("general-settings"),
            providers: document.getElementById("provider-settings")
        };

        if (!pages[page]) return;

        for (const [name, element] of Object.entries(pages)) {
            element.hidden = name != page;
        }

        document.querySelectorAll(".settings-nav-button").forEach(button => {
            button.classList.toggle(
                "active",
                button.dataset.settingsPage === page
            );
        });

        if (page === "providers") {
            await providerManager.loadProviders();
        }
    }
    return { navigate };
}

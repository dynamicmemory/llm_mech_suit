export function createProviderManager() {
    const providerList = document.getElementById("provider-list");

    const modal = document.getElementById("provider-modal");
    const modalTitle = document.getElementById("provider-modal-title");
    const modalClose = document.getElementById("provider-modal-close");
    const cancelButton = document.getElementById("provider-cancel");
    const form = document.getElementById("provider-form");
    const formFields = document.getElementById("provider-form-fields");
    const enabledInput = document.getElementById("provider-enabled");

    const comingSoon = [
        { name: "OpenAI", image: "openai-icon.svg" },
        { name: "Google-Gemini", image: "google-gemini-icon.svg" }
    ];

    let currentProvider = null;

    function closeModal() {
        modal.hidden = true;
        form.reset();
        formFields.replaceChildren();
        currentProvider = null;
    }

    modalClose.addEventListener("click", closeModal);
    cancelButton.addEventListener("click", closeModal);

    modal.addEventListener("click", event => {
        if (event.target === modal)
            closeModal();
    });

    async function openModal(name, configured) {
        try {
            const response = await fetch(
                `/providers/${encodeURIComponent(name)}`
            );

            if (!response.ok)
                throw new Error("Failed to load provider configuration");

            const config = await response.json();

            currentProvider = name;
            modalTitle.textContent = `${configured ? "Edit" : "Add"} ${name}`;

            formFields.replaceChildren();

            for (const [key, value] of Object.entries(config.settings)) {
                const field = document.createElement("div");
                field.className = "provider-form-field";

                const label = document.createElement("label");
                label.textContent = key;

                const input = document.createElement("input");
                input.type = "text";
                input.name = key;
                input.value = value ?? "";

                label.appendChild(input);
                field.appendChild(label);
                formFields.appendChild(field);
            }

            enabledInput.checked = config.enabled;
            modal.hidden = false;
        }
        catch (error) {
            console.error(error);
            alert(error.message);
        }
    }

    form.addEventListener("submit", async event => {
        event.preventDefault();

        if (!currentProvider)
            return;

        const settings = {};

        for (const input of formFields.querySelectorAll("input")) {
            settings[input.name] = input.value;
        }

        try {
            const response = await fetch(
                `/providers/${encodeURIComponent(currentProvider)}/connect`,
                {
                    method: "POST",
                    headers: {
                        "Content-Type": "application/json"
                    },
                    body: JSON.stringify({
                        settings,
                        enabled: enabledInput.checked
                    })
                }
            );

            if (!response.ok) {
                const error = await response.json();
                throw new Error(error.detail || "Failed to connect provider");
            }

            closeModal();
            await loadProviders();
        }
        catch (error) {
            console.error(error);
            alert(error.message);
        }
    });

    async function loadProviders() {
        const response = await fetch("/providers");

        if (!response.ok)
            throw new Error("Failed to load providers");

        const data = await response.json();
        providerList.replaceChildren();

        for (const name of data.supported) {
            const config = data.configured.find(
                provider => provider.name === name
            );

            const card = document.createElement("div");
            card.className = "provider-card";

            const logo = document.createElement("img");
            logo.className = "provider-logo";
            logo.src = `/static/images/providers/${name.toLowerCase()}-icon.svg`;
            logo.alt = `${name} logo`;

            const info = document.createElement("div");
            info.className = "provider-info";

            const title = document.createElement("h3");
            title.textContent = name;

            const status = document.createElement("p");
            status.textContent = config
                ? (config.enabled ? "Configured" : "Disabled")
                : "Not configured";

            info.append(title, status);

            const action = document.createElement("button");
            action.className = "provider-action";
            action.textContent = config ? "Edit" : "Add";

            action.addEventListener("click", () => {
                openModal(name, Boolean(config));
            });

            card.append(logo, info, action);
            providerList.appendChild(card);
        }

        for (const provider of comingSoon) {
            const card = document.createElement("div");
            card.className = "provider-card coming-soon";

            const logo = document.createElement("img");
            logo.className = "provider-logo";
            logo.src = `/static/images/providers/${provider.image}`;
            logo.alt = `${provider.name} logo`;

            const info = document.createElement("div");
            info.className = "provider-info";

            const title = document.createElement("h3");
            title.textContent = provider.name;

            const status = document.createElement("p");
            status.textContent = "Coming soon";

            info.append(title, status);

            const badge = document.createElement("span");
            badge.className = "provider-badge";
            badge.textContent = "Coming soon";

            card.append(logo, info, badge);
            providerList.appendChild(card);
        }
    }

    return { loadProviders };
}

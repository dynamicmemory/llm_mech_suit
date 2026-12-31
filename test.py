import smith


store = smith.ProviderConfigStore()
store.load()

registry = smith.ProviderRegistry()
registry.load(store)

print(registry.list_providers())

for model in registry.list_models():
    print(model.provider, model.id, model.display_name)

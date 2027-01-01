import smith

providers = smith.ProviderManager()
providers.load()

print("Supported:", providers.list_supported_providers())
print("Configured:", [p.name for p in providers.list_configured_providers()])
print("Models:", [(m.provider, m.id) for m in providers.list_models()])

for p in providers.list_configured_providers():
    print(p.name, p.enabled)

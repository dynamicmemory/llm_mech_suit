import smith 

import json
from fastapi import FastAPI, HTTPException
from fastapi.staticfiles import StaticFiles 
from fastapi.responses import FileResponse
from pathlib import Path 
from pydantic import BaseModel, Field 

PYTHON_DEBUG = 0

app = FastAPI()
STATIC_DIR = Path(__file__).parent / "static"

app.mount(
        "/static",
        StaticFiles(directory=STATIC_DIR),
        name="static"
)

# agent = smith.Agent()
provider_manager = smith.ProviderManager()
session_manager = smith.SessionManager()

class ChatRequest(BaseModel):
    message: str
    provider: str 
    model_id: str


class RenameRequest(BaseModel):
    name: str


@app.on_event("startup")
def startup():
    provider_manager.load()


@app.get("/")
def root():
    return FileResponse(STATIC_DIR / "index.html")


# Provider endpoints 
class ProviderConnectRequest(BaseModel):
    settings: dict = Field(default_factory=dict)
    enabled: bool = True 


@app.get("/providers")
def list_providers():
    providers: dict = {"supported": provider_manager.list_supported_providers(),
                       "configured": []
    }

    for config in provider_manager.list_configured_providers():
        providers["configured"].append({
            "name": config.name,
            "enabled": config.enabled
            }
        )

    return providers


@app.get("/providers/{name}")
def get_provider(name: str):
    try:
        config = provider_manager.get_provider_config(name)

        return {"name": config.name,
                "enabled": config.enabled,
                "settings": json.loads(config.settings_json)
                }
    except RuntimeError as e:
        raise HTTPException(status_code=404, detail=str(e))


@app.post("/providers/{name}/connect")
def connect_provider(name: str, request: ProviderConnectRequest):
    config = smith.ProviderConfig()
    config.name = name 
    config.enabled = request.enabled 
    config.settings_json = json.dumps(request.settings)

    try:
        provider_manager.connect_provider(config)
    except RuntimeError as error:
        raise HTTPException(status_code=400, detail=str(error))

    return {"success": True, "provider": name}



@app.delete("/providers/{name}")
def remove_provider(name: str):
    try: 
        provider_manager.remove_provider(name) 
    except RuntimeError as error:
        raise HTTPException(status_code=400, detail=str(error))

    return {"success": True}


@app.get("/models")
def list_models():
    models: list = [] 

    for model in provider_manager.list_models():
        models.append(
                {"provider": model.provider, 
                 "id": model.id,
                 "display_name": model.display_name,
                 }
        )

    return models



@app.post("/models/refresh")
def refresh_models():
    try: 
        provider_manager.refresh_models()
    except RuntimeError as error:
        raise HTTPException(status_code=502, detail=str(error))

    return list_models()


@app.get("/chat")
def chat_page():
    return FileResponse(STATIC_DIR / "index.html")


@app.get("/chat/{session_id}")
def existing_chat_page(session_id: str):
    return FileResponse(STATIC_DIR / "index.html")


@app.post("/chat")
def new_chat(request: ChatRequest):
    session = session_manager.create()

    return run_chat(session, request)


@app.post("/chat/{session_id}")
def existing_chat(session_id: str, request: ChatRequest):
    if session_id not in session_manager.list():
        raise HTTPException(status_code=404, detail="Session not found")

    session = session_manager.get_or_create(session_id)
    return run_chat(session, request)


def run_chat(session, request):
    try: 
        result = smith.run_agent(provider_manager, session, request.message, request.provider, request.model_id)

        session_manager.save(session.session_id)

        if result.status == smith.AgentStatus.FAILED:
            raise HTTPException(status_code=500, detail=result.error)

        return {"session_id": session.session_id,
                "response": result.response.content
                }
    except HTTPException:
        raise
    except Exception as error:
        raise HTTPException(status_code=500, detail=str(error))


@app.post("/create")
def create_session():
    session = session_manager.create()
    session_manager.save(session.session_id)

    return {"session_id": session.session_id,
            "name": session.name
            }


@app.get("/sessions")
def list_sessions():
    sessions = []

    for session_id in session_manager.list():
        session = session_manager.get(session_id)

        sessions.append({
            "session_id": session.session_id,
            "name": session.name,
            "provider": session.provider,
            "model_id": session.model_id
        })

    return sessions


@app.get("/sessions/{session_id}")
def get_session(session_id: str):
    if session_id not in session_manager.list():
        raise HTTPException(status_code=404, detail="Session not found")

    session = session_manager.get(session_id)

    return {
        "session_id": session.session_id,
        "name": session.name,
        "provider": session.provider,
        "model_id": session.model_id,
        "messages": session.get_messages()
    }


@app.patch("/sessions/{session_id}")
def rename_session(session_id: str, request: RenameRequest):
    try:
        session = session_manager.get(session_id)
    except RuntimeError:
        raise HTTPException(status_code=404, detail="Session not found")

    session.name = request.name.strip()
    session_manager.save(session_id)

    return { "session_id": session_id, "name": session.name }


@app.delete("/sessions/{session_id}")
def delete_session(session_id: str):
    try:
        session_manager.remove(session_id)
    except RuntimeError:
        raise HTTPException(status_code=404, detail="Session not found")

    return {"success": True}

import smith 

from fastapi import FastAPI, HTTPException
from fastapi.staticfiles import StaticFiles 
from fastapi.responses import FileResponse
from pathlib import Path 
from pydantic import BaseModel 

PYTHON_DEBUG = 0

app = FastAPI()
STATIC_DIR = Path(__file__).parent / "static"

app.mount(
        "/static",
        StaticFiles(directory=STATIC_DIR),
        name="static"
)

agent = smith.Agent()
session_manager = smith.SessionManager()

class ChatRequest(BaseModel):
    message: str

class RenameRequest(BaseModel):
    name: str


@app.get("/")
def root():
    return FileResponse(STATIC_DIR / "index.html")


@app.get("/chat")
def chat_page():
    return FileResponse(STATIC_DIR / "index.html")


@app.get("/chat/{session_id}")
def existing_chat_page(session_id: str):
    return FileResponse(STATIC_DIR / "index.html")


@app.post("/chat")
def new_chat(request: ChatRequest):
    session = session_manager.create()

    return run_chat(session, request.message)


@app.post("/chat/{session_id}")
def existing_chat(session_id: str, request: ChatRequest):
    if session_id not in session_manager.list():
        raise HTTPException(status_code=404, detail="Session not found")

    session = session_manager.get_or_create(session_id)
    return run_chat(session, request.message)


def run_chat(session, message):
    result = agent.run_text(session, message)

    if PYTHON_DEBUG:
        print("STATUS:", result.status)
        print("ERROR:", result.error)
        print("ROLE:", result.response.role)
        print("CONTENT:", repr(result.response.content))

    if result.error is not None:
        raise HTTPException(status_code=500, detail=result.error)

    session_manager.save(session.session_id)
    return {"session_id": session.session_id,
            "response": result.response.content 
            }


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
        session = session_manager.get_or_create(session_id)

        sessions.append({
            "session_id": session.session_id,
            "name": session.name 
        })

    return sessions


@app.get("/sessions/{session_id}")
def get_session(session_id: str):
    if session_id not in session_manager.list():
        raise HTTPException(status_code=404, detail="Session not found")

    session = session_manager.get(session_id)

    return {"session_id": session.session_id,
            "name": session.name,
            "messages": [{"role": role, "content": content} 
                         for role, content in session.get_messages()
                         ]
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

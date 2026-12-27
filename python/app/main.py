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
session = smith.Session()

class ChatRequest(BaseModel):
    message: str


@app.get("/")
def root():
    return FileResponse(STATIC_DIR / "index.html")


@app.post("/chat")
def chat(request: ChatRequest):
    result = agent.run_text(session, request.message)

    if PYTHON_DEBUG:
        print("STATUS:", result.status)
        print("ERROR:", result.error)
        print("ROLE:", result.response.role)
        print("CONTENT:", repr(result.response.content))

    if result.error is not None: 
        raise HTTPException(status_code=500, detail=result.error)

    return {"response": result.response.content}



import uvicorn
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from backend.routers import memory
from backend.websocket_manager import manager
import asyncio
import threading
import time

app = FastAPI(title="Memory Management Simulator", version="1.0.0")

# CORS middleware to allow frontend to connect
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],  # In production, specify the frontend URL
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# Include routers
app.include_router(memory.router, prefix="/api")

# WebSocket endpoint
@app.websocket("/ws/memory")
async def websocket_endpoint(websocket):
    await manager.connect(websocket)
    try:
        while True:
            # Keep connection alive and receive any messages from client
            data = await websocket.receive_text()
            # For now, we just echo or handle commands if needed
            # But we are pushing updates periodically, so we can ignore incoming messages
            # or handle them to control the simulation.
            # We'll handle simple commands: "start_stress", "stop_stress", etc.
            if data == "start_stress":
                # Start stress test in a background thread
                # We'll implement this in the router or here.
                pass
            elif data == "stop_stress":
                pass
    except Exception as e:
        print(f"WebSocket error: {e}")
    finally:
        manager.disconnect(websocket)

# Background task to push updates every 500ms
async def push_updates():
    while True:
        # Get stats and send to all connected clients
        from backend.ctypes_bindings import get_memory_stats
        stats = get_memory_stats()
        # Also get memory map? We'll need to extend the C API to get memory map.
        # For now, we'll send stats and a placeholder for memory map.
        await manager.broadcast({
            "type": "stats",
            "data": stats
        })
        await asyncio.sleep(0.5)  # 500ms

# Start the background task when the app starts
@app.on_event("startup")
async def startup_event():
    asyncio.create_task(push_updates())

if __name__ == "__main__":
    uvicorn.run("backend.main:app", host="0.0.0.0", port=8000, reload=True)
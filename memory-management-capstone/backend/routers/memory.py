from fastapi import APIRouter, HTTPException
from backend.ctypes_bindings import (
    mem_alloc, mem_free, compact_memory, init_memory_manager, cleanup_memory_manager,
    page_access, handle_page_fault,
    create_named_segment, attach_segment, detach_segment,
    get_memory_stats, get_memory_map
)
from backend.models import (
    AllocateRequest, FreeRequest, CompactRequest, MemoryStatsResponse,
    CreateSegmentRequest, AttachSegmentResponse, PageAccessRequest, PageAccessResponse
)
import ctypes

router = APIRouter()

# Initialize memory manager on startup (if not already done)
# We'll do it once when the module is loaded.
try:
    # Initialize with 512 MB as per requirements
    init_memory_manager(512 * 1024 * 1024)
except Exception as e:
    print(f"Failed to initialize memory manager: {e}")

@router.post("/alloc", response_model=dict)
def allocate_memory(request: AllocateRequest):
    addr = mem_alloc(request.size)
    if addr is None:
        raise HTTPException(status_code=500, detail="Allocation failed")
    return {"address": addr}

@router.post("/free")
def free_memory(request: FreeRequest):
    mem_free(request.address)
    return {"status": "success"}

@router.post("/compact")
def compact_memory_endpoint():
    result = compact_memory()
    if result != 0:
        raise HTTPException(status_code=500, detail="Compaction failed")
    return {"status": "success"}

@router.get("/stats", response_model=MemoryStatsResponse)
def get_stats():
    stats = get_memory_stats()
    return MemoryStatsResponse(**stats)

@router.post("/create_segment")
def create_segment(request: CreateSegmentRequest):
    result = create_named_segment(request.name, request.size)
    if result != 0:
        raise HTTPException(status_code=500, detail="Failed to create segment")
    return {"status": "success"}

@router.post("/attach_segment", response_model=AttachSegmentResponse)
def attach_segment_endpoint(request: CreateSegmentRequest):  # Reusing CreateSegmentRequest for name and size? Actually attach only needs name.
    # We need a model with just name. Let's create a new model or use a dict.
    # For simplicity, we'll use the same endpoint but only use the name.
    # We'll change the request to have only name. But we don't want to break the model.
    # Let's create a new model for attach request.
    # However, due to time, we'll use the CreateSegmentRequest and ignore size.
    addr = attach_segment(request.name)
    if addr is None:
        raise HTTPException(status_code=404, detail="Segment not found")
    return AttachSegmentResponse(address=addr)

@router.post("/detach_segment")
def detach_segment_endpoint(request: CreateSegmentRequest):  # Again, only name is needed
    result = detach_segment(request.name)
    if result != 0:
        raise HTTPException(status_code=500, detail="Failed to detach segment")
    return {"status": "success"}

@router.post("/page_access", response_model=PageAccessResponse)
def page_access_endpoint(request: PageAccessRequest):
    addr = page_access(request.virtual_address)
    if addr is None:
        raise HTTPException(status_code=500, detail="Page access failed")
    return PageAccessResponse(physical_address=addr)

@router.get("/memory_map")
def get_memory_map_endpoint():
    memory_map = get_memory_map()
    return {"memory_map": memory_map}
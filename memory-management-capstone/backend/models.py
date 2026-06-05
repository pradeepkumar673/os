from pydantic import BaseModel
from typing import Optional, Dict, Any

# Memory allocation request
class AllocateRequest(BaseModel):
    size: int  # in bytes

# Memory free request
class FreeRequest(BaseModel):
    address: int  # memory address to free

# Compaction request (no body needed, but we can have an empty one)
class CompactRequest(BaseModel):
    pass

# Memory stats response
class MemoryStatsResponse(BaseModel):
    total_ram: int
    allocated_memory: int
    free_memory: int
    largest_free_block: int
    allocation_count: int
    deallocation_count: int
    compaction_count: int
    fragmentation_percentage: float
    page_fault_count: int
    swap_in_count: int
    swap_out_count: int
    active_threads: int

# Segment creation request
class CreateSegmentRequest(BaseModel):
    name: str
    size: int  # in bytes

# Segment attachment response
class AttachSegmentResponse(BaseModel):
    address: int  # base address of the segment

# Page access request
class PageAccessRequest(BaseModel):
    virtual_address: int

# Page access response
class PageAccessResponse(BaseModel):
    physical_address: int

# WebSocket message types
class StatsUpdate(BaseModel):
    type: str = "stats"
    data: MemoryStatsResponse

class MemoryMapUpdate(BaseModel):
    type: str = "memory_map"
    data: Dict[str, Any]  # We'll define the structure later

class EventLogUpdate(BaseModel):
    type: str = "event_log"
    data: str  # or list of events

# We can add more models as needed.
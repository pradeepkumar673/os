import ctypes
import os
import sys
from typing import Optional, List, Dict

# Load the shared library
# Try to find the library in the same directory or in the lib directory
def load_memory_manager():
    # Get the directory of this script
    script_dir = os.path.dirname(os.path.abspath(__file__))
    # Possible paths for the shared library
    lib_paths = [
        os.path.join(script_dir, '..', 'src', 'libmemmanager.so'),
        os.path.join(script_dir, 'libmemmanager.so'),
        '/usr/local/lib/libmemmanager.so',
        '/usr/lib/libmemmanager.so',
    ]

    lib = None
    for path in lib_paths:
        if os.path.exists(path):
            try:
                lib = ctypes.CDLL(path)
                print(f"Loaded shared library from {path}")
                break
            except OSError as e:
                print(f"Failed to load {path}: {e}")
                continue

    if lib is None:
        raise RuntimeError("Could not load libmemmanager.so. Make sure it is compiled and in one of the expected paths.")

    return lib

# Load the library
try:
    _lib = load_memory_manager()
except RuntimeError as e:
    print(f"Error: {e}")
    sys.exit(1)

# Define the return and argument types for the functions
# mem_alloc
_lib.mem_alloc.argtypes = [ctypes.c_size_t]
_lib.mem_alloc.restype = ctypes.c_void_p

# mem_free
_lib.mem_free.argtypes = [ctypes.c_void_p]
_lib.mem_free.restype = None

# compact_memory
_lib.compact_memory.argtypes = []
_lib.compact_memory.restype = ctypes.c_int

# init_memory_manager
_lib.init_memory_manager.argtypes = [ctypes.c_size_t]
_lib.init_memory_manager.restype = ctypes.c_int

# cleanup_memory_manager
_lib.cleanup_memory_manager.argtypes = []
_lib.cleanup_memory_manager.restype = None

# page_access
_lib.page_access.argtypes = [ctypes.c_void_p]
_lib.page_access.restype = ctypes.c_void_p

# handle_page_fault
_lib.handle_page_fault.argtypes = [ctypes.c_void_p]
_lib.handle_page_fault.restype = ctypes.c_int

# create_named_segment
_lib.create_named_segment.argtypes = [ctypes.c_char_p, ctypes.c_size_t]
_lib.create_named_segment.restype = ctypes.c_int

# attach_segment
_lib.attach_segment.argtypes = [ctypes.c_char_p]
_lib.attach_segment.restype = ctypes.c_void_p

# detach_segment
_lib.detach_segment.argtypes = [ctypes.c_char_p]
_lib.detach_segment.restype = ctypes.c_int

# get_memory_stats
# We need to define the struct for the stats
class MemoryStats(ctypes.Structure):
    _fields_ = [
        ("total_ram", ctypes.c_size_t),
        ("allocated_memory", ctypes.c_size_t),
        ("free_memory", ctypes.c_size_t),
        ("largest_free_block", ctypes.c_size_t),
        ("allocation_count", ctypes.c_size_t),
        ("deallocation_count", ctypes.c_size_t),
        ("compaction_count", ctypes.c_size_t),
        ("fragmentation_percentage", ctypes.c_double),
        ("page_fault_count", ctypes.c_size_t),
        ("swap_in_count", ctypes.c_size_t),
        ("swap_out_count", ctypes.c_size_t),
        ("active_threads", ctypes.c_size_t),
    ]

_lib.get_memory_stats.argtypes = [ctypes.Pointer(MemoryStats)]
_lib.get_memory_stats.restype = None

# get_memory_map
# Define the MemoryBlock struct to match the C struct
class MemoryBlock(ctypes.Structure):
    _fields_ = [
        ("address", ctypes.c_void_p),
        ("size", ctypes.c_size_t),
        ("is_free", ctypes.c_int),
    ]

# The function expects a pointer to a pointer to MemoryBlock and a pointer to size_t
_lib.get_memory_map.argtypes = [ctypes.Pointer(ctypes.Pointer(MemoryBlock)), ctypes.Pointer(ctypes.c_size_t)]
_lib.get_memory_map.restype = None
# Function to free the memory allocated by get_memory_map
_lib.free_memory_map.argtypes = [ctypes.Pointer(MemoryBlock)]
_lib.free_memory_map.restype = None

# Helper functions to call the C functions
def mem_alloc(size: int) -> Optional[int]:
    """Allocate memory and return the address as an integer."""
    addr = _lib.mem_alloc(size)
    if addr:
        return ctypes.addressof(ctypes.c_char.from_address(addr))  # Actually, we can just return the addr as int
    return None

def mem_free(addr: int) -> None:
    """Free memory at the given address."""
    _lib.mem_free(ctypes.c_void_p(addr))

def compact_memory() -> int:
    """Compact memory and return status."""
    return _lib.compact_memory()

def init_memory_manager(total_ram: int) -> int:
    """Initialize the memory manager."""
    return _lib.init_memory_manager(total_ram)

def cleanup_memory_manager() -> None:
    """Cleanup the memory manager."""
    _lib.cleanup_memory_manager()

def page_access(virtual_addr: int) -> Optional[int]:
    """Access a virtual address and return the physical address."""
    addr = _lib.page_access(ctypes.c_void_p(virtual_addr))
    if addr:
        return ctypes.addressof(ctypes.c_char.from_address(addr))
    return None

def handle_page_fault(virtual_addr: int) -> int:
    """Handle a page fault for the given virtual address."""
    return _lib.handle_page_fault(ctypes.c_void_p(virtual_addr))

def create_named_segment(name: str, size: int) -> int:
    """Create a named segment."""
    return _lib.create_named_segment(name.encode('utf-8'), size)

def attach_segment(name: str) -> Optional[int]:
    """Attach to a named segment and return the base address."""
    addr = _lib.attach_segment(name.encode('utf-8'))
    if addr:
        return ctypes.addressof(ctypes.c_char.from_address(addr))
    return None

def detach_segment(name: str) -> int:
    """Detach from a named segment."""
    return _lib.detach_segment(name.encode('utf-8'))

def get_memory_stats() -> dict:
    """Get memory statistics and return as a dictionary."""
    stats = MemoryStats()
    _lib.get_memory_stats(ctypes.byref(stats))
    return {
        "total_ram": stats.total_ram,
        "allocated_memory": stats.allocated_memory,
        "free_memory": stats.free_memory,
        "largest_free_block": stats.largest_free_block,
        "allocation_count": stats.allocation_count,
        "deallocation_count": stats.deallocation_count,
        "compaction_count": stats.compaction_count,
        "fragmentation_percentage": stats.fragmentation_percentage,
        "page_fault_count": stats.page_fault_count,
        "swap_in_count": stats.swap_in_count,
        "swap_out_count": stats.swap_out_count,
        "active_threads": stats.active_threads,
    }

def get_memory_map() -> List[Dict]:
    """Get memory map and return as a list of dictionaries."""
    blocks_ptr = ctypes.Pointer(MemoryBlock)()
    count = ctypes.c_size_t()
    _lib.get_memory_map(ctypes.byref(blocks_ptr), ctypes.byref(count))
    result = []
    if blocks_ptr and count.value > 0:
        # Cast the pointer to an array of MemoryBlock
        arr = ctypes.cast(blocks_ptr, ctypes.Pointer(MemoryBlock * count.value))
        for i in range(count.value):
            block = arr[0][i]
            # Convert the address (which is a c_void_p) to an integer
            addr = int(block.address)
            result.append({
                "address": addr,
                "size": block.size,
                "is_free": block.is_free
            })
        # Now, free the memory allocated by the C function
        _lib.free_memory_map(blocks_ptr)
    return result
# Memory Management for Multi-threaded Applications

A comprehensive operating system capstone project simulating memory management techniques including contiguous allocation, demand paging, and segmented memory management. Designed for multi-threaded applications with thread-safe operations and real-time visualization.

## Features

- **Contiguous Memory Allocator**: Buddy system with compaction, first-fit/best-fit options
- **Demand Paging System**: Clock algorithm page replacement, page fault handling
- **Segmented Memory Manager**: Named segments with reader/writer locks
- **Thread Safety**: All operations protected with pthread mutexes and rwlocks
- **Real-time Monitoring**: WebSocket-based live statistics and memory map visualization
- **Stress Testing**: Configurable multi-threaded allocation/deallocation tests

## Architecture

```
memory-management-capstone/
├── src/                    # C source code (shared library)
├── backend/                # Python FastAPI backend
├── frontend/               # React + Vite frontend
├── stress_test.c           # Multi-threaded stress test
├── Makefile                # Build script for C library
├── run.sh                  # Convenience script to build and run
└── README.md
```

### C Shared Library (`libmemmanager.so`)

Implements three memory management modules:
1. **Contiguous Allocator**: Manages 512MB RAM with 4KB blocks
2. **Paging System**: 4KB pages, configurable frames, Clock algorithm
3. **Segmentation**: Named segments with attach/detach operations

### Python Backend

- Loads C library via ctypes
- RESTful API for memory operations
- WebSocket endpoint for real-time updates
- Automatic memory map broadcast every 500ms

### React Frontend

- Real-time memory map grid (color-coded blocks)
- Live metric cards (fragmentation, page faults, etc.)
- Charts showing historical trends
- Event log with color-coded entries
- Control panel for stress testing and manual operations
- Module tabs for detailed views

## Prerequisites

- **Linux** or **Windows with WSL2** installed (for Windows users, we recommend using WSL2 Ubuntu)
- **GCC** (for compiling C library)
- **Python 3.11+** 
- **Node.js 18+** and **npm**

## Installation & Usage

### 1. Build the C Shared Library

```bash
cd memory-management-capstone
make
```

### 2. Install Backend Dependencies

```bash
cd backend
pip install -r requirements.txt
```

### 3. Install Frontend Dependencies

```bash
cd frontend
npm install
```

### 4. Run the Application

```bash
./run.sh
```

This script will:
1. Build the C library (if not already built)
2. Start the FastAPI backend on `http://localhost:8000`
3. Start the Vite frontend on `http://localhost:3000`

Open your browser to `http://localhost:3000` to view the dashboard.

### 5. Running the Stress Test

```bash
gcc stress_test.c -o stress_test -L. -lmemmanager -lpthread
./stress_test
```

Note: For Windows users, it is recommended to run these commands in a WSL2 terminal.

## Project Structure Details

### src/
- `memory_manager.h` - Public API header
- `memory_manager.c` - Main implementation
- `allocator.c` + `allocator.h` - Contiguous memory allocator
- `paging.c` + `paging.h` - Demand paging system
- `segmentation.c` + `segmentation.h` - Segmented memory manager
- `utils.c` + `utils.h` - Helper functions and logging

### backend/
- `main.py` - FastAPI application entry point
- `ctypes_bindings.py` - Python bindings for C library
- `models.py` - Pydantic models for API
- `websocket_manager.py` - WebSocket connection handling
- `routers/memory.py` - API route definitions

### frontend/
- `src/App.tsx` - Main application component
- `src/components/` - Reusable UI components
- `src/services/` - Service layer for API communication
- `vite.config.ts` - Vite configuration with proxy to backend

## Design Highlights

### Thread Safety
- All public API functions are thread-safe
- Contiguous allocator uses pthread mutex
- Segmentation uses pthread rwlock for concurrent reads
- Paging uses mutex for page table/frame table access

### Memory Visualization
- Frontend displays memory as a grid of cells
- Each cell represents two 4KB blocks (8KB total)
- Color coding:
  - Green: Both blocks free
  - Yellow: One block allocated, one free
  - Red: Both blocks allocated
- Hover tooltip shows address range and block states

### Real-time Updates
- Backend broadcasts memory statistics every 500ms via WebSocket
- Frontend updates metric charts and memory map without full reload
- Event log shows allocation/deallocation/page fault/compaction events

### Stress Testing
- Configurable number of threads (default 20)
- Random allocation sizes (4KB to 1MB)
- 70% allocation probability, 30% free probability
- Runs for configurable duration (default 30 seconds)

## Implementation Notes

### Contiguous Allocator
- First-fit algorithm with block splitting
- Coalescing of adjacent free blocks on free
- Compaction by moving allocated blocks to low memory
- Tracks fragmentation as (largest free block / total free) × 100

### Paging System
- Simulated backing store (4× physical memory size)
- Clock algorithm for page replacement (preferred)
- Page table per process (using thread ID as proxy)
- Handles page faults by swapping pages in/out
- Tracks page fault rate and swap counts

### Segmentation
- Global segment descriptor table (fixed size)
- Named segments with base, limit, permissions
- Reference counting for attachments
- Uses allocator for actual memory allocation

## Future Improvements

1. **LRU Page Replacement**: Implement as alternative to Clock algorithm
2. **Better Memory Map API**: More efficient binary format for WebSocket
3. **Segment Destruction**: Ability to remove segments entirely
4. **Advanced Allocators**: Buddy system implementation
5. **Performance Counters**: Hardware-like metrics (TLB hits, etc.)
6. **Dockerization**: Containerize for consistent deployment

## License

MIT License - feel free to use for educational purposes.

## Acknowledgments

- Inspired by operating systems concepts (silberschatz, tanenbaum)
- Built with modern full-stack practices
- Created as a capstone project for operating systems course
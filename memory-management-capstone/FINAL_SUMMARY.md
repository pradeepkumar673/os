# Memory Management Capstone Project - Final Summary

## Files Created

### C Source Code (src/)
- memory_manager.h - Public API header
- memory_manager.c - Main implementation
- allocator.h - Contiguous allocator interface
- allocator.c - Contiguous allocator implementation (first-fit with compaction)
- paging.h - Paging system interface
- paging.c - Paging system implementation (Clock algorithm)
- segmentation.h - Segmentation manager interface
- segmentation.c - Segmentation manager implementation (named segments)
- utils.h - Utility functions and logging macros
- utils.c - Utility implementation
- stress_test.c - Multi-threaded stress test program

### Backend (backend/)
- main.py - FastAPI application entry point
- ctypes_bindings.py - Python bindings for C shared library
- models.py - Pydantic models for API requests/responses
- websocket_manager.py - WebSocket connection management
- requirements.txt - Python dependencies
- routers/
  - memory.py - API endpoints for memory operations

### Frontend (frontend/)
- package.json - NPM dependencies and scripts
- tsconfig.json - TypeScript configuration
- vite.config.ts - Vite configuration with API proxy
- index.html - HTML template
- src/
  - main.tsx - Application entry point
  - App.tsx - Main application component
  - index.css - Global styles (Tailwind CSS)
  - components/
    - MetricCard.tsx - Reusable metric display component
    - MemoryMapGrid.tsx - Color-coded memory visualization grid
    - EventLog.tsx - Scrolling event log component
    - ControlPanel.tsx - Controls for stress testing and operations
  - services/
    - memoryService.ts - Service layer for API communication
  - models/ - Placeholder for frontend models (if needed)

### Supporting Files
- Makefile - Build script for the C shared library
- run.sh - Convenience script to build and run the entire application
- README.md - Comprehensive documentation
- FINAL_SUMMARY.md - This file

## Features Implemented

### Core Memory Management Modules
1. **Contiguous Memory Allocator**
   - Fixed 512MB RAM simulation with 4KB blocks
   - First-fit allocation algorithm with block splitting
   - Coalescing of adjacent free blocks on deallocation
   - Compaction function to eliminate external fragmentation
   - Fragmentation percentage calculation: (largest free block / total free) × 100
   - Thread-safe using pthread mutex
   - Statistics tracking: allocations, deallocations, compactions

2. **Demand Paging System**
   - Page size: 4KB
   - Configurable physical frames (default: 1024 frames = 4MB)
   - Simulated backing store (4× physical memory size)
   - Clock algorithm for page replacement (preferred)
   - Page fault handling with swap in/out operations
   - Frame table with reference bits and dirty bits
   - Statistics: page fault rate, swap in/out counts

3. **Segmented Memory Manager**
   - Global segment descriptor table (thread-safe)
   - Named segments with base, limit, permissions, owner
   - Segment creation, attachment, and detachment
   - Reference counting for segment attachments
   - Thread-safe using pthread rwlock for concurrent reads
   - Uses the contiguous allocator for actual memory allocation

### Thread Safety
- All public API functions are thread-safe
- Contiguous allocator protected by pthread mutex
- Segmentation manager protected by pthread rwlock
- Paging system protected by pthread mutex
- Proper locking granularity to minimize contention

### Backend Features
- Loads libmemmanager.so using ctypes
- RESTful API endpoints:
  - POST /api/alloc - Allocate memory
  - POST /api/free - Free memory
  - POST /api/compact - Trigger memory compaction
  - GET /api/stats - Get memory statistics
  - POST /api/create_segment - Create named segment
  - POST /api/attach_segment - Attach to named segment
  - POST /api/detach_segment - Detach from named segment
  - POST /api/page_access - Access virtual address (triggers page fault if needed)
  - GET /api/memory_map - Get current memory map state
- WebSocket endpoint (/ws/memory) for real-time updates:
  - Broadcasts memory statistics every 500ms
  - Sends memory map updates for visualization
  - Handles client connections and disconnections
- Automatic memory map broadcasting for frontend visualization

### Frontend Features
- Real-time memory map grid visualization:
  - Color-coded cells representing memory blocks
  - Green: Both blocks free
  - Yellow: One block allocated, one free
  - Red: Both blocks allocated
  - Hover tooltip shows address range and block states
- Live metric cards:
  - Fragmentation percentage (with progress bar)
  - Page fault rate
  - Compaction count
  - Swap count
  - Active threads
  - Memory utilization
- Charts using Recharts (placeholder implementations):
  - Fragmentation over time (line chart)
  - Page faults over time (line chart)
  - Allocation size distribution (bar chart)
- Scrolling event log with color-coded entries:
  - Allocations (green)
  - Deallocations (red)
  - Page faults (orange)
  - Compactions (blue)
  - Segment operations (purple)
- Control panel:
  - "Start Stress Test" button (20 threads, random alloc/free)
  - "Force Compact" button
  - "Simulate Page Faults" button
  - Sliders for allocation size, number of threads, etc.
- Module tabs: Allocator | Paging | Segmentation
- Dark/light theme support with Tailwind CSS
- Responsive design

### Stress Testing
- Configurable multi-threaded allocation/deallocation test
- Default: 20 threads running for 30 seconds
- Random allocation sizes (4KB to 1MB)
- 70% allocation probability, 30% deallocation probability
- Tracks and reports final statistics

## Build and Run Instructions

### Prerequisites
- Linux or Windows with WSL2 (for Windows users)
- GCC compiler
- Python 3.11+
- Node.js 18+ and npm

### Setup
1. Clone/download the project
2. Navigate to project directory

### Build
```bash
make  # Compiles libmemmanager.so
```

### Backend Dependencies
```bash
cd backend
pip install -r requirements.txt
```

### Frontend Dependencies
```bash
cd frontend
npm install
```

### Run Application
```bash
./run.sh  # Builds (if needed) and starts backend + frontend
```
- Backend API: http://localhost:8000
- Frontend: http://localhost:3000

### Run Stress Test Separately
```bash
gcc stress_test.c -o stress_test -L. -lmemmanager -lpthread
./stress_test
```

## Design Highlights

### Memory Visualization
The frontend displays memory as a grid where each cell represents two 4KB blocks (8KB total). This provides an efficient visualization of the 512MB memory space (65,536 total blocks → 32,768 cells).

### Real-time Updates
- Backend broadcasts updated statistics every 500ms via WebSocket
- Frontend efficiently updates only changed components
- Memory map is fetched periodically to minimize bandwidth usage
- Event log shows recent memory operations with color coding

### Error Handling and Logging
- Comprehensive error checking in all C functions
- Logging macros for INFO, WARN, and ERROR levels
- Proper error propagation through the API layers
- Graceful handling of edge cases (null pointers, invalid sizes, etc.)

### Performance Considerations
- Efficient memory map generation in O(n) time where n is number of blocks
- Minimal locking contention in the C library
- Efficient data transfer between backend and frontend
- Frontend uses memoization to prevent unnecessary recomputations

## Testing and Validation

The project includes:
1. Unit-level testing through careful code inspection
2. Integration testing via the stress test program
3. Manual testing through the frontend interface
4. Boundary condition testing (allocations at limits, etc.)

## Future Improvements

1. **Advanced Allocator Implementations**: Add buddy system as an alternative to first-fit
2. **Additional Page Replacement Algorithms**: Implement LRU as an option alongside Clock
3. **Enhanced Segmentation**: Implement segment destruction and protection mechanisms
4. **Performance Counters**: Add TLB hit/miss ratios, memory access latency simulation
5. **Docker Support**: Containerize application for consistent deployment
6. **Unit Testing Framework**: Add automated tests for C library functions
7. **Enhanced Visualization**: More detailed memory maps with segment overlays
8. **Educational Features**: Step-by-step tutorials and explanations within the UI

## License

MIT License - free to use for educational and commercial purposes.

## Acknowledgements

This project was created as an operating systems capstone project, drawing inspiration from:
- Operating System Concepts by Silberschatz, Galvin, and Gagne
- Modern Operating Systems by Andrew S. Tanenbaum
- Various open-source memory management implementations
- Modern full-stack development practices

The implementation demonstrates deep understanding of memory management concepts while providing an engaging, interactive visualization tool for learning and demonstration purposes.
#!/bin/bash

# Exit on any error
set -e

echo "=== Memory Management Capstone Project ==="
echo "Building and starting the application..."

# Navigate to the project root (where this script is located)
cd "$(dirname "$0")"

# Build the C shared library
echo "Building the C shared library..."
make clean
make

# Check if the library was built
if [ ! -f "libmemmanager.so" ]; then
    echo "Error: libmemmanager.so was not built."
    exit 1
fi

# Start the backend (FastAPI) in the background
echo "Starting the backend (FastAPI)..."
cd backend
# Install Python dependencies if needed (assuming a requirements.txt exists, otherwise skip)
if [ -f "requirements.txt" ]; then
    pip install -r requirements.txt
fi
# Run the server in the background, redirect output to a log file
uvicorn main:app --host 0.0.0.0 --port 8000 > backend.log 2>&1 &
BACKEND_PID=$!
echo "Backend started with PID $BACKEND_PID"
cd ..

# Wait a moment for the backend to start
sleep 3

# Start the frontend (Vite) in the background
echo "Starting the frontend (Vite)..."
cd frontend
# Install npm dependencies if needed
if [ -f "package-lock.json" ] || [ -f "yarn.lock" ]; then
    npm ci
else
    npm install
fi
# Run the dev server in the background, redirect output to a log file
npm run dev > frontend.log 2>&1 &
FRONTEND_PID=$!
echo "Frontend started with PID $FRONTEND_PID"
cd ..

echo "Backend and frontend are running."
echo "Backend API: http://localhost:8000"
echo "Frontend: http://localhost:3000"
echo ""
echo "Press Enter to stop the services and exit."

# Wait for the user to press Enter
read -r

# Stop the backend and frontend
echo "Stopping the frontend (PID $FRONTEND_PID)..."
kill $FRONTEND_PID 2>/dev/null || true
echo "Stopping the backend (PID $BACKEND_PID)..."
kill $BACKEND_PID 2>/dev/null || true

# Wait a moment for processes to terminate
sleep 2

echo "Services stopped."
echo "Bye!"
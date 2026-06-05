import React, { useState } from 'react';
import { memoryService } from '../services/memoryService';

export const ControlPanel: React.FC = () => {
  const [allocSize, setAllocSize] = useState(4096); // 4KB
  const [numThreads, setNumThreads] = useState(20);
  const [isStressTestRunning, setIsStressTestRunning] = useState(false);

  const handleStartStressTest = async () => {
    setIsStressTestRunning(true);
    try {
      // We'll call a backend endpoint to start stress test, but for now we'll just log.
      // In a real app, we'd have a WebSocket command or a REST endpoint.
      console.log(`Starting stress test with ${numThreads} threads and allocation size ${allocSize}`);
      // We'll simulate by just setting a flag and maybe updating the UI.
    } catch (err) {
      console.error('Failed to start stress test', err);
    } finally {
      setIsStressTestRunning(false);
    }
  };

  const handleForceCompact = async () => {
    try {
      // Call the compact endpoint
      await fetch('/api/compact', { method: 'POST' });
      alert('Compaction triggered');
    } catch (err) {
      console.error('Failed to compact memory', err);
      alert('Compaction failed');
    }
  };

  const handleSimulatePageFaults = async () => {
    try {
      // We don't have an endpoint for this yet, but we can call page_access with random addresses.
      // For simplicity, we'll just log.
      console.log('Simulating page faults...');
      alert('Page fault simulation triggered (not fully implemented)');
    } catch (err) {
      console.error('Failed to simulate page faults', err);
    }
  };

  return (
    <div className="space-y-4">
      <div>
        <label className="block text-sm font-medium text-gray-700 dark:text-gray-300 mb-1">
          Allocation Size (bytes)
        </label>
        <input
          type="number"
          className="block w-full p-2 border border-gray-300 rounded-md dark:bg-gray-700 dark:border-gray-600 dark:text-gray-300"
          min="4096"
          step="4096"
          value={allocSize}
          onChange={(e) => setAllocSize(parseInt(e.target.value) || 4096)}
        />
      </div>

      <div>
        <label className="block text-sm font-medium text-gray-700 dark:text-gray-300 mb-1">
          Number of Threads
        </label>
        <input
          type="number"
          className="block w-full p-2 border border-gray-300 rounded-md dark:bg-gray-700 dark:border-gray-600 dark:text-gray-300"
          min="1"
          max="100"
          value={numThreads}
          onChange={(e) => setNumThreads(parseInt(e.target.value) || 20)}
        />
      </div>

      <div className="flex flex-col sm:flex-row sm:gap-3">
        <button
          onClick={handleStartStressTest}
          disabled={isStressTestRunning}
          className={`w-full py-2 px-4 bg-indigo-600 text-white rounded-md hover:bg-indigo-700 disabled:bg-indigo-400 disabled:cursor-not-allowed
            ${isStressTestRunning ? 'bg-indigo-400' : ''}`}
        >
          {isStressTestRunning ? 'Running...' : 'Start Stress Test'}
        </button>

        <button
          onClick={handleForceCompact}
          className="w-full py-2 px-4 bg-gray-600 text-white rounded-md hover:bg-gray-700"
        >
          Force Compact
        </button>

        <button
          onClick={handleSimulatePageFaults}
          className="w-full py-2 px-4 bg-green-600 text-white rounded-md hover:bg-green-700"
        >
          Simulate Page Faults
        </button>
      </div>
    </div>
  );
};
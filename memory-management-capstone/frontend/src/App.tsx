import React, { useState, useEffect } from 'react';
import { MetricCard } from './components/MetricCard';
import { MemoryMapGrid } from './components/MemoryMapGrid';
import { EventLog } from './components/EventLog';
import { ControlPanel } from './components/ControlPanel';
import { memoryService } from './services/memoryService';

function App() {
  const [stats, setStats] = useState<any>(null);
  const [memoryMap, setMemoryMap] = useState<any[]>([]);
  const [eventLog, setEventLog] = useState<string[]>([]);
  const [tabs, setTabs] = useState<string>('dashboard'); // dashboard, allocator, paging, segmentation

  useEffect(() => {
    // Fetch initial stats
    memoryService.getStats().then(setStats);
    // Fetch memory map
    memoryService.getMemoryMap().then(setMemoryMap);
    // Subscribe to events (we'll simulate by polling for simplicity)
    const interval = setInterval(async () => {
      const newStats = await memoryService.getStats();
      setStats(newStats);
      const newMap = await memoryService.getMemoryMap();
      setMemoryMap(newMap);
    }, 500);
    return () => clearInterval(interval);
  }, []);

  // Handle events from WebSocket (simplified: we'll just add a log entry periodically)
  useEffect(() => {
    const interval = setInterval(() => {
      // In a real app, we'd get events from WebSocket
      // For now, we'll add a dummy event every few seconds
      setEventLog(prev => [`[${new Date().toLocaleTimeString()}] System check`].concat(prev.slice(0, 9)));
    }, 3000);
    return () => clearInterval(interval);
  }, []);

  return (
    <div className="min-h-screen bg-gray-50 dark:bg-gray-900 text-gray-800 dark:text-gray-100">
      <header className="bg-white dark:bg-gray-800 shadow-md">
        <div className="max-w-7xl mx-auto px-4 sm:px-6 lg:px-8 py-4">
          <h1 className="text-2xl font-bold">Memory Management Capstone</h1>
        </div>
      </header>

      <nav className="bg-white dark:bg-gray-800 border-b border-gray-200 dark:border-gray-700">
        <div className="max-w-7xl mx-auto px-4 sm:px-6 lg:px-8">
          <div className="flex space-x-4 py-3">
            <button
              className={`
                px-3 py-2 text-sm font-medium
                ${tabs === 'dashboard' ? 'border-b-2 border-indigo-500 text-indigo-600' : 'text-gray-500 hover:text-gray-700'}
              `}
              onClick={() => setTabs('dashboard')}
            >
              Dashboard
            </button>
            <button
              className={`
                px-3 py-2 text-sm font-medium
                ${tabs === 'allocator' ? 'border-b-2 border-indigo-500 text-indigo-600' : 'text-gray-500 hover:text-gray-700'}
              `}
              onClick={() => setTabs('allocator')}
            >
              Allocator
            </button>
            <button
              className={`
                px-3 py-2 text-sm font-medium
                ${tabs === 'paging' ? 'border-b-2 border-indigo-500 text-indigo-600' : 'text-gray-500 hover:text-gray-700'}
              `}
              onClick={() => setTabs('paging')}
            >
              Paging
            </button>
            <button
              className={`
                px-3 py-2 text-sm font-medium
                ${tabs === 'segmentation' ? 'border-b-2 border-indigo-500 text-indigo-600' : 'text-gray-500 hover:text-gray-700'}
              `}
              onClick={() => setTabs('segmentation')}
            >
              Segmentation
            </button>
          </div>
        </div>
      </nav>

      <main className="max-w-7xl mx-auto px-4 sm:px-6 lg:px-8 py-8">
        {tabs === 'dashboard' && (
          <>
            <div className="grid grid-cols-1 gap-6 mb-6">
              {/* Metric Cards */}
              <div className="grid grid-cols-2 md:grid-cols-4 gap-4">
                <MetricCard title="Fragmentation" value={stats?.fragmentation_percentage?.toFixed(2) + '%'} />
                <MetricCard title="Page Fault Rate" value={stats?.page_fault_count?.toString()} />
                <MetricCard title="Compaction Count" value={stats?.compaction_count?.toString()} />
                <MetricCard title="Swap Count" value={(stats?.swap_in_count || 0) + (stats?.swap_out_count || 0)} />
              </div>

              {/* Memory Map */}
              <div className="bg-white dark:bg-gray-800 rounded-lg shadow">
                <div className="px-4 py-3 font-semibold text-gray-700 dark:text-gray-200 border-b dark:border-gray-700">
                  Memory Map
                </div>
                <div className="p-4">
                  <MemoryMapGrid blocks={memoryMap} />
                </div>
              </div>
            </div>

            <div className="grid grid-cols-1 gap-6">
              {/* Graphs (placeholder) */}
              <div className="bg-white dark:bg-gray-800 rounded-lg shadow">
                <div className="px-4 py-3 font-semibold text-gray-700 dark:text-gray-200 border-b dark:border-gray-700">
                  Charts
                </div>
                <div className="p-6">
                  <p className="text-gray-500 dark:text-gray-400">Charts would go here (using Recharts)</p>
                </div>
              </div>

              {/* Event Log and Control Panel */}
              <div className="flex flex-col md:flex-row gap-6">
                <div className="flex-1 bg-white dark:bg-gray-800 rounded-lg shadow">
                  <div className="px-4 py-3 font-semibold text-gray-700 dark:text-gray-200 border-b dark:border-gray-700">
                    Event Log
                  </div>
                  <div className="p-4">
                    <EventLog logs={eventLog} />
                  </div>
                </div>

                <div className="w-64 bg-white dark:bg-gray-800 rounded-lg shadow">
                  <div className="px-4 py-3 font-semibold text-gray-700 dark:text-gray-200 border-b dark:border-gray-700">
                    Controls
                  </div>
                  <div className="p-4">
                    <ControlPanel />
                  </div>
                </div>
              </div>
            </div>
          </>
        )}

        {tabs === 'allocator' && (
          <div>
            <h2 className="text-xl font-semibold mb-4">Allocator Module</h2>
            <p className="text-gray-600 dark:text-gray-300">
              Detailed allocator view would go here.
            </p>
          </div>
        )}

        {tabs === 'paging' && (
          <div>
            <h2 className="text-xl font-semibold mb-4">Paging Module</h2>
            <p className="text-gray-600 dark:text-gray-300">
              Detailed paging view would go here.
            </p>
          </div>
        )}

        {tabs === 'segmentation' && (
          <div>
            <h2 className="text-xl font-semibold mb-4">Segmentation Module</h2>
            <p className="text-gray-600 dark:text-gray-300">
              Detailed segmentation view would go here.
            </p>
          </div>
        )}
      </main>
    </div>
  );
}

export default App;
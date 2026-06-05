import React from 'react';

interface EventLogProps {
  logs: string[];
}

export const EventLog: React.FC<EventLogProps> = ({ logs }) => {
  return (
    <div className="space-y-2 max-h-64 overflow-y-auto">
      {logs.map((log, index) => (
        <div key={index} className="px-3 py-1 text-xs font-mono bg-gray-50 dark:bg-gray-700 rounded">
          {log}
        </div>
      ))}
    </div>
  );
};
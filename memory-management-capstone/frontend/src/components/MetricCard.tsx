import React from 'react';

interface MetricCardProps {
  title: string;
  value: string;
}

export const MetricCard: React.FC<MetricCardProps> = ({ title, value }) => {
  return (
    <div className="bg-white dark:bg-gray-800 rounded-lg shadow p-4">
      <h3 className="text-lg font-medium text-gray-900 dark:text-gray-100 mb-2">{title}</h3>
      <p className="text-2xl font-bold text-indigo-600 dark:text-indigo-400">{value}</p>
    </div>
  );
};
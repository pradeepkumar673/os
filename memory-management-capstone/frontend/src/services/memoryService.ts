import { MemoryStatsResponse } from '../models'; // Adjust the path if necessary

// Base URL for the API (handled by Vite proxy)
const API_BASE = '/api';

export const memoryService = {
  // Memory allocation
  alloc: async (size: number): Promise<{ address: number }> => {
    const response = await fetch(`${API_BASE}/alloc`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ size }),
    });
    if (!response.ok) {
      throw new Error('Allocation failed');
    }
    return response.json();
  },

  // Memory free
  free: async (address: number): Promise<{ status: string }> => {
    const response = await fetch(`${API_BASE}/free`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ address }),
    });
    if (!response.ok) {
      throw new Error('Free failed');
    }
    return response.json();
  },

  // Compact memory
  compact: async (): Promise<{ status: string }> => {
    const response = await fetch(`${API_BASE}/compact`, {
      method: 'POST',
    });
    if (!response.ok) {
      throw new Error('Compaction failed');
    }
    return response.json();
  },

  // Get memory statistics
  getStats: async (): Promise<MemoryStatsResponse> => {
    const response = await fetch(`${API_BASE}/stats`);
    if (!response.ok) {
      throw new Error('Failed to fetch stats');
    }
    return response.json();
  },

  // Create a named segment
  createSegment: async (name: string, size: number): Promise<{ status: string }> => {
    const response = await fetch(`${API_BASE}/create_segment`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ name, size }),
    });
    if (!response.ok) {
      throw new Error('Failed to create segment');
    }
    return response.json();
  },

  // Attach to a named segment
  attachSegment: async (name: string): Promise<{ address: number }> => {
    const response = await fetch(`${API_BASE}/attach_segment`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ name }), // We are only sending the name
    });
    if (!response.ok) {
      throw new Error('Failed to attach segment');
    }
    return response.json();
  },

  // Detach from a named segment
  detachSegment: async (name: string): Promise<{ status: string }> => {
    const response = await fetch(`${API_BASE}/detach_segment`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ name }),
    });
    if (!response.ok) {
      throw new Error('Failed to detach segment');
    }
    return response.json();
  },

  // Access a virtual address (page access)
  pageAccess: async (virtualAddress: number): Promise<{ physical_address: number }> => {
    const response = await fetch(`${API_BASE}/page_access`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ virtual_address: virtualAddress }),
    });
    if (!response.ok) {
      throw new Error('Page access failed');
    }
    return response.json();
  },

  // Get memory map (now implemented in the backend)
  getMemoryMap: async (): Promise<any[]> => {
    const response = await fetch(`${API_BASE}/memory_map`);
    if (!response.ok) {
      throw new Error('Failed to fetch memory map');
    }
    const data = await response.json();
    return data.memory_map;
  },
};
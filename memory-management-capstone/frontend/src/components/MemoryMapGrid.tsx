import React, { useMemo } from 'react';

// Constants
const TOTAL_MEMORY = 512 * 1024 * 1024; // 512MB
const BLOCK_SIZE = 4096; // 4KB
const TOTAL_BLOCKS = TOTAL_MEMORY / BLOCK_SIZE; // 131072
const CELL_SIZE_IN_BLOCKS = 2; // each cell represents 2 blocks
const GRID_WIDTH = 256; // number of cells per row
const GRID_HEIGHT = 256; // number of cells per column
// GRID_WIDTH * GRID_HEIGHT * CELL_SIZE_IN_BLOCKS = 256*256*2 = 131072, matches TOTAL_BLOCKS

interface MemoryBlock {
  address: number; // starting address of the block
  size: number; // size in bytes
  is_free: number; // 1 if free, 0 if allocated
}

interface Cell {
  state: number; // 0: both free, 1: first free second allocated, 2: first allocated second free, 3: both allocated
  allocated1: boolean;
  allocated2: boolean;
  cellIndex: number;
}

const getColorClass = (state: number): string => {
  switch (state) {
    case 0: // both free
      return 'bg-green-500';
    case 1: // first free, second allocated
    case 2: // first allocated, second free
      return 'bg-yellow-400';
    case 3: // both allocated
      return 'bg-red-500';
    default:
      return 'bg-gray-200';
  }
};

const getTooltip = (cell: Cell): string => {
  const startAddress = cell.cellIndex * (CELL_SIZE_IN_BLOCKS * BLOCK_SIZE); // each cell is 2 blocks * 4KB = 8KB
  const endAddress = startAddress + (CELL_SIZE_IN_BLOCKS * BLOCK_SIZE) - 1;
  const state1 = cell.allocated1 ? 'Allocated' : 'Free';
  const state2 = cell.allocated2 ? 'Allocated' : 'Free';
  return `0x${startAddress.toString(16).padStart(8, '0')}-0x${endAddress.toString(16).padStart(8, '0')}\nBlock 1: ${state1}\nBlock 2: ${state2}`;
};

interface MemoryMapGridProps {
  blocks: MemoryBlock[]; // memory map from the allocator
}

export const MemoryMapGrid: React.FC<MemoryMapGridProps> = ({ blocks }) => {
  // Convert memory map to a boolean array indicating allocated blocks (true) or free (false)
  const blockAllocated = useMemo(() => {
    const allocated = new Array(TOTAL_BLOCKS).fill(false);
    for (const block of blocks) {
      if (!block.is_free) {
        const startBlock = Math.floor(block.address / BLOCK_SIZE);
        const numBlocks = Math.floor(block.size / BLOCK_SIZE);
        for (let i = 0; i < numBlocks; i++) {
          const index = startBlock + i;
          if (index < TOTAL_BLOCKS) {
            allocated[index] = true;
          }
        }
      }
    }
    return allocated;
  }, [blocks]);

  // Compute the state for each cell
  const cells = useMemo(() => {
    const cellArray: Cell[] = [];
    for (let cellIndex = 0; cellIndex < GRID_WIDTH * GRID_HEIGHT; cellIndex++) {
      const blockIndex1 = cellIndex * CELL_SIZE_IN_BLOCKS;
      const blockIndex2 = blockIndex1 + 1;
      const allocated1 = blockAllocated[blockIndex1];
      const allocated2 = blockAllocated[blockIndex2];
      let state = 0;
      if (allocated1) state += 2;
      if (allocated2) state += 1;
      cellArray.push({ state, allocated1, allocated2, cellIndex });
    }
    return cellArray;
  }, [blockAllocated]);

  if (blocks.length === 0) {
    return <div className="text-center py-8">No memory map data available</div>;
  }

  return (
    <div className="bg-white dark:bg-gray-800 rounded-lg shadow overflow-hidden">
      <div className="flex items-center justify-between px-4 py-3 border-b dark:border-gray-700">
        <h3 className="font-semibold text-gray-900 dark:text-gray-100">Memory Map (Physical)</h3>
        <div className="flex items-center space-x-3 text-sm">
          <div className="flex items-center">
            <div className="w-3 h-3 bg-green-500 mr-1"></div>
            <span>Free</span>
          </div>
          <div className="flex items-center">
            <div className="w-3 h-3 bg-yellow-400 mr-1"></div>
            <span>Partial</span>
          </div>
          <div className="flex items-center">
            <div className="w-3 h-3 bg-red-500 mr-1"></div>
            <span>Allocated</span>
          </div>
        </div>
      </div>
      <div className="relative">
        <div className="grid grid-cols-[256px] grid-rows-[256px] gap-0 p-0">
          {cells.map((cell) => (
            <div
              key={cell.cellIndex}
              className={`w-2 h-2 ${getColorClass(cell.state)}`}
              title={getTooltip(cell)}
            />
          ))}
        </div>
        {/* Optional: overlay to show axes labels */}
        <div className="absolute inset-0 pointer-none grid grid-cols-[256px] grid-rows-[256px] gap-0">
          {/* We can add row and column labels if needed, but for now we skip to keep it simple */}
        </div>
      </div>
    </div>
  );
};
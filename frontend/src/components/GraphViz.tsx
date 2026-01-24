/* eslint-disable @typescript-eslint/no-explicit-any */
"use client";

import { useEffect, useState, useRef, useCallback } from 'react';
import dynamic from 'next/dynamic';

// Define the shape of a Node for TypeScript
interface GraphNode {
  id: string;
  group: string;
  name: string;
  x?: number;
  y?: number;
  z?: number;
}

interface GraphData {
  nodes: GraphNode[];
  links: any[];
}

// Dynamically import ForceGraph3D with SSR disabled
const ForceGraph3D = dynamic(() => import('react-force-graph-3d'), {
  ssr: false
});

export default function GraphViz({ onNodeClick }: { onNodeClick?: (node: GraphNode) => void }) {
  const [graphData, setGraphData] = useState<GraphData>({ nodes: [], links: [] });
  // Use 'any' for the ref because the library types are complex/incomplete
  const fgRef = useRef<any>(null);

  useEffect(() => {
    fetch('http://localhost:8080/api/graph')
      .then(res => res.json())
      .then(data => setGraphData(data))
      .catch(err => console.error("Graph fetch error:", err));
  }, []);

  const handleClick = useCallback((node: GraphNode) => {
    if (!fgRef.current) return;

    // Safety check: ensure coordinates exist before moving camera
    if (typeof node.x === 'number' && typeof node.y === 'number' && typeof node.z === 'number') {
      const distance = 40;
      const distRatio = 1 + distance / Math.hypot(node.x, node.y, node.z);

      fgRef.current.cameraPosition(
        { x: node.x * distRatio, y: node.y * distRatio, z: node.z * distRatio },
        node,
        3000
      );
    }

    if (onNodeClick) {
      onNodeClick(node);
    }
  }, [onNodeClick]);

  return (
    <div className="h-full w-full bg-gray-900">
      <ForceGraph3D
        ref={fgRef}
        graphData={graphData}
        nodeLabel="name"
        nodeAutoColorBy="group"
        linkDirectionalArrowLength={3.5}
        nodeOpacity={0.9}
        backgroundColor="#111827"
        onNodeClick={(node: any) => handleClick(node as GraphNode)}
      />
    </div>
  );
}
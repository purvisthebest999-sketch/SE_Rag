"use client";

import { useEffect, useState, useRef } from 'react';
import dynamic from 'next/dynamic';

// Dynamically import ForceGraph3D with SSR disabled
const ForceGraph3D = dynamic(() => import('react-force-graph-3d'), {
  ssr: false
});

export default function GraphViz() {
  const [graphData, setGraphData] = useState({ nodes: [], links: [] });
  const fgRef = useRef();

  useEffect(() => {
    // Fetch data from C++ Backend
    fetch('http://localhost:8080/api/graph')
      .then(res => res.json())
      .then(data => setGraphData(data))
      .catch(err => console.error("Failed to fetch graph:", err));
  }, []);

  return (
    <div className="h-full w-full bg-gray-900">
      <ForceGraph3D
        ref={fgRef}
        graphData={graphData}
        nodeLabel="name"
        nodeAutoColorBy="group"
        linkDirectionalArrowLength={3.5}
        linkDirectionalArrowRelPos={1}
        // Visual Tweaks
        nodeOpacity={0.9}
        linkOpacity={0.3}
        backgroundColor="#111827" // Tailwind gray-900
      />
    </div>
  );
}
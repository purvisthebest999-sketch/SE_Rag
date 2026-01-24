/* eslint-disable @typescript-eslint/no-explicit-any */
"use client";

import { useEffect, useState, useRef, useMemo } from 'react';
import dynamic from 'next/dynamic';

// --- Configuration ---
const COLORS: {[key: string]: string} = {
  Chunk: '#3b82f6',     // Blue
  Concept: '#ec4899',   // Pink
  Document: '#10b981',  // Green (New: For File Nodes)
  Selected: '#ef4444',  // Red (The active node)
  Dimmed: 'rgba(255, 255, 255, 0.1)' // Ghosted nodes
};

// Types
interface GraphNode {
  id: string;
  group: string;
  name: string;
  x?: number;
  y?: number;
  z?: number;
}

interface GraphLink {
  source: string | GraphNode;
  target: string | GraphNode;
}

interface GraphData {
  nodes: GraphNode[];
  links: GraphLink[];
}

const ForceGraph3D = dynamic(() => import('react-force-graph-3d'), { ssr: false });

export default function GraphViz({ 
  onNodeClick, 
  selectedNodeId 
}: { 
  onNodeClick?: (node: GraphNode) => void,
  selectedNodeId?: string | null
}) {
  const [graphData, setGraphData] = useState<GraphData>({ nodes: [], links: [] });
  const fgRef = useRef<any>(null);

  useEffect(() => {
    fetch('http://localhost:8080/api/graph')
      .then(res => res.json())
      .then(data => setGraphData(data))
      .catch(err => console.error(err));
  }, []);

  // --- Highlighting Logic ---
  const { highlightNodes } = useMemo(() => {
    const hNodes = new Set<string>();
    const hLinks = new Set<string>();

    if (selectedNodeId && graphData.nodes.length > 0) {
      hNodes.add(selectedNodeId);
      
      // Find neighbors
      graphData.links.forEach(link => {
        const sourceId = typeof link.source === 'object' ? (link.source as any).id : link.source;
        const targetId = typeof link.target === 'object' ? (link.target as any).id : link.target;

        if (sourceId === selectedNodeId) {
          hNodes.add(targetId);
          hLinks.add(`${sourceId}-${targetId}`);
        }
        if (targetId === selectedNodeId) {
          hNodes.add(sourceId);
          hLinks.add(`${sourceId}-${targetId}`);
        }
      });
    }
    return { highlightNodes: hNodes, highlightLinks: hLinks };
  }, [selectedNodeId, graphData]);

  return (
    <div className="h-full w-full bg-gray-900">
      <ForceGraph3D
        ref={fgRef}
        graphData={graphData}
        nodeLabel="name"
        nodeAutoColorBy="group"
        linkDirectionalArrowLength={3.5}
        backgroundColor="#111827"
        
        // 1. Smart Node Coloring
        nodeColor={(node: any) => {
          // A. If nothing is selected, show standard colors
          if (!selectedNodeId) {
             return COLORS[node.group] || COLORS.Chunk; 
          }

          // B. If node is part of the highlight set
          if (highlightNodes.has(node.id)) {
             // 1. The Active Node -> Red
             if (node.id === selectedNodeId) return COLORS.Selected;
             
             // 2. Neighbors -> Keep their Type Color (Blue/Pink/Green)
             // This fulfills your request to distinguish them!
             return COLORS[node.group] || COLORS.Chunk; 
          }

          // C. Unrelated nodes -> Dimmed
          return COLORS.Dimmed;
        }}
        
        nodeOpacity={1} 

        // 2. Highlight Links
        linkWidth={link => {
            const sourceId = typeof link.source === 'object' ? (link.source as any).id : link.source;
            const targetId = typeof link.target === 'object' ? (link.target as any).id : link.target;
            
            // Show link if both ends are highlighted
            if (highlightNodes.has(sourceId) && highlightNodes.has(targetId)) return 2;
            return 0; // Hide unrelated links completely
        }}
        
        linkOpacity={0.5}

        // 3. Click Interaction
        onNodeClick={(node: any) => {
          if (onNodeClick) onNodeClick(node as GraphNode);
        }}
      />
    </div>
  );
}
/* eslint-disable @typescript-eslint/no-explicit-any */
"use client";

import { useEffect, useState, useRef, useMemo } from 'react';
import dynamic from 'next/dynamic';

const COLORS: {[key: string]: string} = {
  Chunk: '#3b82f6',     
  Concept: '#ec4899',   
  Document: '#10b981',  
  Selected: '#ef4444',  
  Dimmed: 'rgba(255, 255, 255, 0.1)' 
};

interface GraphNode {
  id: string;
  group: string;
  name: string;
  x?: number; y?: number; z?: number;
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
  selectedNodeId,
  hoveredNodeId // New Prop
}: { 
  onNodeClick?: (node: GraphNode) => void,
  selectedNodeId?: string | null,
  hoveredNodeId?: string | null
}) {
  const [graphData, setGraphData] = useState<GraphData>({ nodes: [], links: [] });
  const fgRef = useRef<any>(null);

  // Active Node is either what's clicked OR what's being hovered
  // Hover takes priority for visual feedback
  const activeNodeId = hoveredNodeId || selectedNodeId;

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

    if (activeNodeId && graphData.nodes.length > 0) {
      hNodes.add(activeNodeId);
      
      graphData.links.forEach(link => {
        const sourceId = typeof link.source === 'object' ? (link.source as any).id : link.source;
        const targetId = typeof link.target === 'object' ? (link.target as any).id : link.target;

        if (sourceId === activeNodeId) {
          hNodes.add(targetId);
          hLinks.add(`${sourceId}-${targetId}`);
        }
        if (targetId === activeNodeId) {
          hNodes.add(sourceId);
          hLinks.add(`${sourceId}-${targetId}`);
        }
      });
    }
    return { highlightNodes: hNodes, highlightLinks: hLinks };
  }, [activeNodeId, graphData]);

  return (
    <div className="h-full w-full bg-gray-900">
      <ForceGraph3D
        ref={fgRef}
        graphData={graphData}
        nodeLabel="name"
        nodeAutoColorBy="group"
        linkDirectionalArrowLength={3.5}
        backgroundColor="#111827"
        
        nodeColor={(node: any) => {
          if (!activeNodeId) return COLORS[node.group] || COLORS.Chunk; 

          if (highlightNodes.has(node.id)) {
             if (node.id === activeNodeId) return COLORS.Selected;
             return COLORS[node.group] || COLORS.Chunk; 
          }
          return COLORS.Dimmed;
        }}
        
        nodeOpacity={1} 
        
        linkWidth={link => {
            const sourceId = typeof link.source === 'object' ? (link.source as any).id : link.source;
            const targetId = typeof link.target === 'object' ? (link.target as any).id : link.target;
            if (highlightNodes.has(sourceId) && highlightNodes.has(targetId)) return 2;
            return 0;
        }}
        
        linkOpacity={0.5}

        onNodeClick={(node: any) => {
          if (onNodeClick) onNodeClick(node as GraphNode);
        }}
      />
    </div>
  );
}
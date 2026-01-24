"use client";
import { useState } from 'react';
import SearchInterface from '@/components/SearchInterface';
import GraphViz from '@/components/GraphViz';
import QuizGenerator from '@/components/QuizGenerator';

export default function Home() {
  const [activeTab, setActiveTab] = useState<'search' | 'quiz'>('search');
  
  // SINGLE SOURCE OF TRUTH FOR SELECTION
  // This state now controls BOTH the graph highlighting AND the sidebar details
  const [selectedNode, setSelectedNode] = useState<{ id: string } | null>(null);

  return (
    <main className="flex h-screen w-screen overflow-hidden font-sans">
      <div className="w-2/5 h-full flex flex-col border-r border-gray-200">
        <div className="flex border-b border-gray-300 bg-gray-100">
          <button onClick={() => setActiveTab('search')} className={`flex-1 py-3 text-sm font-bold ${activeTab === 'search' ? 'bg-white text-blue-600 border-b-2 border-blue-600' : 'text-gray-500'}`}>Search</button>
          <button onClick={() => setActiveTab('quiz')} className={`flex-1 py-3 text-sm font-bold ${activeTab === 'quiz' ? 'bg-white text-green-600 border-b-2 border-green-600' : 'text-gray-500'}`}>Quiz</button>
        </div>

        <div className="flex-1 overflow-hidden">
          {activeTab === 'search' 
            ? <SearchInterface 
                selectedNodeId={selectedNode?.id || null} 
                onSelectNode={(node) => {
                    // Check if we are clearing selection
                    if (!node.id) setSelectedNode(null);
                    else setSelectedNode(node);
                }} 
              /> 
            : <QuizGenerator />}
        </div>
      </div>

      <div className="w-3/5 h-full relative bg-gray-900">
        <GraphViz 
            selectedNodeId={selectedNode?.id || null}
            onNodeClick={(node) => setSelectedNode(node)} 
        />
      </div>
      <div className="absolute top-4 right-4 bg-black/80 p-3 rounded-lg text-white text-xs backdrop-blur-sm shadow-lg pointer-events-none border border-gray-700">
          <h4 className="font-bold mb-2 uppercase tracking-wider text-gray-400">Graph Legend</h4>
          
          <div className="flex items-center gap-2 mb-1">
            <span className="w-3 h-3 rounded-full bg-blue-500 inline-block"></span> 
            <span>Document Chunk (Part)</span>
          </div>
          
          <div className="flex items-center gap-2 mb-1">
            <span className="w-3 h-3 rounded-full bg-emerald-500 inline-block"></span> 
            <span>Document File (Source)</span>
          </div>
          
          <div className="flex items-center gap-2 mb-1">
            <span className="w-3 h-3 rounded-full bg-pink-500 inline-block"></span> 
            <span>Concept / Topic</span>
          </div>

          <div className="mt-2 pt-2 border-t border-gray-600 flex items-center gap-2">
            <span className="w-3 h-3 rounded-full bg-red-500 inline-block"></span> 
            <span>Selected Node</span>
          </div>
        </div>
    </main>
  );
}
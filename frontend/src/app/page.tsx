/* eslint-disable @typescript-eslint/no-explicit-any */
"use client";
import { useState } from 'react';
import SearchInterface from '@/components/SearchInterface'; // USE NEW COMPONENT
import GraphViz from '@/components/GraphViz';
import QuizGenerator from '@/components/QuizGenerator';

export default function Home() {
  const [activeTab, setActiveTab] = useState<'search' | 'quiz'>('search');
  const [selectedNode, setSelectedNode] = useState<any>(null);

  return (
    <main className="flex h-screen w-screen overflow-hidden font-sans">
      
      {/* Left Panel */}
      <div className="w-2/5 h-full flex flex-col border-r border-gray-200">
        <div className="flex border-b border-gray-300 bg-gray-100">
          <button 
            onClick={() => setActiveTab('search')}
            className={`flex-1 py-3 text-sm font-semibold transition-colors ${
              activeTab === 'search' ? 'bg-white text-blue-600 border-b-2 border-blue-600' : 'text-gray-500'
            }`}
          >
            Search & Explore
          </button>
          <button 
            onClick={() => setActiveTab('quiz')}
            className={`flex-1 py-3 text-sm font-semibold transition-colors ${
              activeTab === 'quiz' ? 'bg-white text-green-600 border-b-2 border-green-600' : 'text-gray-500'
            }`}
          >
            Practice Quiz
          </button>
        </div>

        <div className="flex-1 overflow-hidden">
          {activeTab === 'search' 
            ? <SearchInterface selectedNode={selectedNode} /> 
            : <QuizGenerator />}
        </div>
      </div>

      {/* Right Panel */}
      <div className="w-3/5 h-full relative bg-gray-900">
        <GraphViz onNodeClick={setSelectedNode} />
      </div>
    </main>
  );
}
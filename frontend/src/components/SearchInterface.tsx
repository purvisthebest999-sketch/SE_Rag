/* eslint-disable react-hooks/set-state-in-effect */
/* eslint-disable @typescript-eslint/no-explicit-any */
"use client";
import { useState, useEffect } from 'react';
import axios from 'axios';
import ReactMarkdown from 'react-markdown';

interface SearchResult {
  text: string;
  filename: string;
  score: number;
  page: number;
}

interface NodeDetails {
  id: string;
  type: string;
  text?: string;
  name?: string;
  neighbors: { id: string, name: string, type: string }[];
}

export default function SearchInterface({ selectedNode }: { selectedNode: any }) {
  const [query, setQuery] = useState('');
  const [results, setResults] = useState<SearchResult[]>([]);
  const [nodeDetails, setNodeDetails] = useState<NodeDetails | null>(null);
  const [mode, setMode] = useState<'search' | 'details'>('search');

    const fetchNodeDetails = async (id: string) => {
    try {
      const res = await axios.post('http://localhost:8080/api/node', { id });
      setNodeDetails(res.data);
    } catch (err) {
      console.error(err);
    }
  };


  // Switch to details view when a graph node is clicked
  useEffect(() => {
    if (selectedNode) {
      setMode('details');
      fetchNodeDetails(selectedNode.id);
    }
  }, [selectedNode]);


  const handleSearch = async () => {
    if (!query.trim()) return;
    setMode('search');
    try {
      const res = await axios.post('http://localhost:8080/api/chat', { query });
      // Ensure we set an array (handle potential empty response)
      setResults(Array.isArray(res.data) ? res.data : []);
    } catch (err) {
      console.error(err);
    }
  };

  return (
    <div className="flex flex-col h-full bg-white border-r border-gray-200">
      
      {/* Search Bar */}
      <div className="p-4 border-b border-gray-200 bg-gray-50">
        <div className="flex gap-2">
          <input
            className="flex-1 p-2 border border-gray-300 rounded text-black"
            value={query}
            onChange={(e) => setQuery(e.target.value)}
            onKeyDown={(e) => e.key === 'Enter' && handleSearch()}
            placeholder="Search for concepts or text..."
          />
          <button onClick={handleSearch} className="px-4 py-2 bg-blue-600 text-white rounded font-bold">
            Search
          </button>
        </div>
      </div>

      {/* Results Area */}
      <div className="flex-1 overflow-y-auto p-4 bg-gray-100">
        
        {/* MODE: Node Details (Graph Click) */}
        {mode === 'details' && nodeDetails && (
          <div className="space-y-4">
            <button onClick={() => setMode('search')} className="text-blue-600 text-sm hover:underline">← Back to Results</button>
            <div className="bg-white p-4 rounded shadow border-l-4 border-pink-500">
              <h2 className="text-xl font-bold text-gray-800">{nodeDetails.name || "Document Chunk"}</h2>
              <span className="text-xs font-mono bg-gray-200 px-2 py-1 rounded text-gray-600">{nodeDetails.type}</span>
              {nodeDetails.text && (
                 <div className="mt-3 text-gray-700 text-sm">
                    <ReactMarkdown>{nodeDetails.text}</ReactMarkdown>
                 </div>
              )}
            </div>
            
            <h3 className="font-bold text-gray-500 text-xs uppercase mt-4">Related Nodes</h3>
            <div className="grid grid-cols-1 gap-2">
                {nodeDetails.neighbors?.map((n, i) => (
                    <div key={i} onClick={() => fetchNodeDetails(n.id)} className="p-2 bg-white border rounded cursor-pointer hover:bg-gray-50 flex items-center gap-2">
                        <div className={`w-2 h-2 rounded-full ${n.type === 'Chunk' ? 'bg-blue-500' : 'bg-pink-500'}`} />
                        <span className="text-sm text-gray-700">{n.name}</span>
                    </div>
                ))}
            </div>
          </div>
        )}

        {/* MODE: Search Results */}
        {mode === 'search' && (
          <div className="space-y-4">
            {results.map((res, i) => (
              <div key={i} className="bg-white p-4 rounded shadow-sm border border-gray-200 hover:shadow-md transition-shadow">
                
                {/* Header: Filename + Page + Score + Link */}
                <div className="flex justify-between items-start mb-2">
                  <div className="flex flex-col">
                    <span className="text-sm font-bold text-blue-700">
                      {res.filename}
                    </span>
                    <span className="text-xs text-gray-500 font-mono">
                      Page {res.page}
                    </span>
                  </div>
                  
                  <div className="flex items-center gap-3">
                    <span className="text-xs font-bold text-green-600 bg-green-50 px-2 py-1 rounded">
                      {(res.score * 100).toFixed(0)}% Match
                    </span>
                    
                    {/* The "Go to Section" Button */}
                    <a 
                      href={`https://satsang-exam-pdfs.s3.us-east-1.amazonaws.com/${res.filename}#page=${res.page}`}
                      target="_blank" 
                      rel="noopener noreferrer"
                      className="text-xs bg-blue-100 text-blue-700 px-2 py-1 rounded hover:bg-blue-200 transition-colors flex items-center gap-1"
                    >
                      Go to PDF ↗
                    </a>
                  </div>
                </div>

                {/* Content */}
                <div className="text-sm text-gray-700 line-clamp-4 mt-2">
                  <ReactMarkdown>{res.text}</ReactMarkdown>
                </div>
              </div>
            ))}
          </div>
        )}
      </div>
    </div>
  );
}
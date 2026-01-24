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
  id: string; 
}

interface NodeDetails {
  id: string;
  type: string;
  text?: string;
  name?: string;
  filename?: string; // <--- New Field
  page?: number;     // <--- New Field
  neighbors: { id: string, name: string, type: string }[];
}

interface SearchInterfaceProps {
  selectedNodeId: string | null;
  onSelectNode: (node: { id: string, group?: string, name?: string }) => void;
  onHoverNode: (id: string | null) => void;
}

export default function SearchInterface({ selectedNodeId, onSelectNode, onHoverNode }: SearchInterfaceProps) {
  const [query, setQuery] = useState('');
  const [limit, setLimit] = useState(5);
  const [results, setResults] = useState<SearchResult[]>([]);
  const [nodeDetails, setNodeDetails] = useState<NodeDetails | null>(null);

  useEffect(() => {
    if (selectedNodeId) {
      axios.post('http://localhost:8080/api/node', { id: selectedNodeId })
        .then(res => setNodeDetails(res.data))
        .catch(err => console.error(err));
    } else {
      setNodeDetails(null);
    }
  }, [selectedNodeId]);

  const handleSearch = async () => {
    if (!query.trim()) return;
    onSelectNode({ id: '' });
    try {
      const res = await axios.post('http://localhost:8080/api/chat', { query, limit });
      setResults(Array.isArray(res.data) ? res.data : []);
    } catch (err) {
      setResults([]);
    }
  };

  return (
    <div className="flex flex-col h-full bg-white border-r border-gray-200">
      <div className="p-4 border-b border-gray-200 bg-gray-50 flex flex-col gap-3">
        <div className="flex gap-2">
          <input
            className="flex-1 p-2 border border-gray-300 rounded text-black text-sm"
            value={query}
            onChange={(e) => setQuery(e.target.value)}
            onKeyDown={(e) => e.key === 'Enter' && handleSearch()}
            placeholder="Search..."
          />
          <button onClick={handleSearch} className="px-4 py-1 bg-blue-600 text-white rounded font-bold text-sm">Search</button>
        </div>
        <div className="flex items-center gap-2 text-sm text-gray-600">
            <span>Results:</span>
            <select 
                value={limit} 
                onChange={(e) => setLimit(Number(e.target.value))}
                className="p-1 border border-gray-300 rounded bg-white text-black"
            >
                <option value={3}>3</option>
                <option value={5}>5</option>
                <option value={10}>10</option>
                <option value={20}>20</option>
            </select>
        </div>
      </div>

      <div className="flex-1 overflow-y-auto p-4 bg-gray-100">
        
        {/* VIEW 1: DETAILS */}
        {nodeDetails ? (
          <div className="space-y-4">
            <button 
              onClick={() => onSelectNode({ id: '' })} 
              className="text-blue-600 text-sm hover:underline font-medium mb-2"
            >
              ← Back to Results
            </button>
            
            <div className="bg-white p-4 rounded-lg shadow-sm border-l-4 border-pink-500">
              <div className="flex justify-between items-start mb-2">
                  <h2 className="text-xl font-bold text-gray-800">{nodeDetails.name || "Chunk"}</h2>
                  
                  {/* NEW: PDF Link for Details View */}
                  {nodeDetails.filename && nodeDetails.page && (
                      <a 
                          href={`https://satsang-exam-pdfs.s3.us-east-1.amazonaws.com/${nodeDetails.filename}#page=${nodeDetails.page}`} 
                          target="_blank" 
                          rel="noopener noreferrer"
                          className="text-xs bg-blue-100 text-blue-700 px-2 py-1 rounded hover:bg-blue-200 whitespace-nowrap"
                      >
                          PDF P{nodeDetails.page} ↗
                      </a>
                  )}
              </div>
              
              {nodeDetails.text && (
                 <div className="mt-3 text-gray-700 text-sm"><ReactMarkdown>{nodeDetails.text}</ReactMarkdown></div>
              )}
            </div>
            
            <h3 className="font-bold text-gray-500 text-xs uppercase mt-4">Connections</h3>
            <div className="grid grid-cols-1 gap-2">
                {nodeDetails.neighbors?.map((n, i) => (
                    <div 
                      key={i} 
                      onClick={() => onSelectNode({ id: n.id, name: n.name, group: n.type })} 
                      className="p-2 bg-white border rounded cursor-pointer hover:bg-blue-50 flex items-center gap-2"
                    >
                        <div className={`w-2 h-2 rounded-full ${n.type === 'Chunk' ? 'bg-blue-500' : 'bg-pink-500'}`} />
                        <span className="text-sm text-gray-700">{n.name}</span>
                    </div>
                ))}
            </div>
          </div>
        ) : (
          /* VIEW 2: SEARCH RESULTS */
          <div className="space-y-4">
            {results.map((res, i) => (
              <div 
                key={i} 
                onClick={() => onSelectNode({ id: res.id, name: res.filename })}
                onMouseEnter={() => onHoverNode(res.id)}
                onMouseLeave={() => onHoverNode(null)}
                className={`bg-white p-4 rounded shadow-sm border cursor-pointer transition-all ${selectedNodeId === res.id ? 'ring-2 ring-blue-500 border-blue-500' : 'border-gray-200 hover:shadow-md'}`}
              >
                <div className="flex justify-between mb-2">
                  <span className="text-xs font-mono text-blue-600 bg-blue-50 px-2 py-1 rounded">{res.filename} - P{res.page}</span>
                  <div className="flex items-center gap-2">
                      <span className="text-xs font-bold text-green-600 bg-green-50 px-2 py-1 rounded border border-green-100">
                        {(res.score * 100).toFixed(0)}%
                      </span>
                      <a 
                          href={`https://satsang-exam-pdfs.s3.us-east-1.amazonaws.com/${res.filename}#page=${res.page}`} 
                          target="_blank" 
                          onClick={(e) => e.stopPropagation()} 
                          className="text-xs bg-blue-100 text-blue-700 px-2 py-1 rounded hover:bg-blue-200"
                      >
                          PDF ↗
                      </a>
                  </div>
                </div>
                <div className="text-sm text-gray-700 line-clamp-3">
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
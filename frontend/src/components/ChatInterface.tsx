"use client";
import { useState } from 'react';
import axios from 'axios';
// FIX: Use 'Markdown' instead of default import
import Markdown from 'react-markdown'; 

export default function ChatInterface() {
  const [query, setQuery] = useState('');
  const [messages, setMessages] = useState<{role: string, content: string}[]>([]);
  const [loading, setLoading] = useState(false);

  const handleSearch = async () => {
    if (!query.trim()) return;
    const newMsgs = [...messages, { role: 'user', content: query }];
    setMessages(newMsgs);
    setLoading(true);
    setQuery('');

    try {
      const res = await axios.post('http://localhost:8080/api/chat', { query });
      setMessages([...newMsgs, { role: 'assistant', content: res.data.answer }]);
    } catch (err) {
      setMessages([...newMsgs, { role: 'assistant', content: 'Error: Server unreachable.' }]);
    } finally {
      setLoading(false);
    }
  };

  return (
    <div className="flex flex-col h-full bg-white border-r border-gray-200">
      <div className="p-4 border-b border-gray-200 bg-gray-50">
        <h1 className="text-xl font-bold text-gray-800">GraphRAG Study Tool</h1>
      </div>

      <div className="flex-1 overflow-y-auto p-4 space-y-4">
        {messages.map((msg, i) => (
          <div key={i} className={`flex ${msg.role === 'user' ? 'justify-end' : 'justify-start'}`}>
            <div className={`max-w-[80%] p-3 rounded-lg ${
              msg.role === 'user' ? 'bg-blue-600 text-white' : 'bg-gray-100 text-gray-800'
            }`}>
              {/* FIX: Use Markdown component */}
              <Markdown>{msg.content}</Markdown>
            </div>
          </div>
        ))}
        {loading && <div className="text-gray-500 text-sm italic">Thinking...</div>}
      </div>

      <div className="p-4 border-t border-gray-200 bg-white">
        <div className="flex gap-2">
          <input
            className="flex-1 p-2 border border-gray-300 rounded text-black"
            value={query}
            onChange={(e) => setQuery(e.target.value)}
            onKeyDown={(e) => e.key === 'Enter' && handleSearch()}
            placeholder="Ask a question..."
          />
          <button 
            onClick={handleSearch}
            className="px-4 py-2 bg-blue-600 text-white rounded hover:bg-blue-700"
          >
            Send
          </button>
        </div>
      </div>
    </div>
  );
}
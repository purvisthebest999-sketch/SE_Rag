import ChatInterface from '@/components/ChatInterface';
import GraphViz from '@/components/GraphViz';

export default function Home() {
  return (
    <main className="flex h-screen w-screen overflow-hidden">
      {/* Left Panel: Chat (40% width) */}
      <div className="w-2/5 h-full">
        <ChatInterface />
      </div>

      {/* Right Panel: Graph (60% width) */}
      <div className="w-3/5 h-full relative">
        <GraphViz />
        {/* Overlay Legend */}
        <div className="absolute top-4 right-4 bg-black/50 p-2 rounded text-white text-xs pointer-events-none">
          <p><span className="text-blue-400">●</span> Chunk</p>
          <p><span className="text-pink-400">●</span> Concept</p>
        </div>
      </div>
    </main>
  );
}
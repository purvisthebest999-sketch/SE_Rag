//
// Created by Purv Patel on 1/6/26.
//
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>

#include "core/PdfParser.h"
#include "core/Chunker.h"
#include "core/OllamaClient.h"
#include "core/Neo4jClient.h"

namespace fs = std::filesystem;

// Configuration Constants (Hardcoded for now, could be CLI args later)
const std::string PDF_DIRECTORY = "data_corpus"; // Folder containing your PDFs
const std::string OLLAMA_HOST = "http://localhost:11434";
const std::string NEO4J_URI = "http://localhost:7474";
const std::string NEO4J_USER = "neo4j";
const std::string NEO4J_PASS = "password";

int main() {
    try {
        std::cout << "=== Starting GraphRAG Ingestion Pipeline ===" << std::endl;

        // 1. Initialize Clients
        std::cout << "[Init] Connecting to Ollama at " << OLLAMA_HOST << "..." << std::endl;
        core::OllamaClient ollama("nomic-embed-text", OLLAMA_HOST);
        core::OllamaClient conceptClient("tinyllama", OLLAMA_HOST);
        if (!ollama.isRunning()) {
            std::cerr << "ERROR: Ollama is not reachable. Is 'ollama serve' running?" << std::endl;
            return 1;
        }

        std::cout << "[Init] Connecting to Neo4j at " << NEO4J_URI << "..." << std::endl;
        core::Neo4jClient neo4j(NEO4J_URI, NEO4J_USER, NEO4J_PASS);
        if (!neo4j.isConnected()) {
            std::cerr << "ERROR: Neo4j is not reachable. Is Docker running?" << std::endl;
            return 1;
        }

        // 2. Setup Database Schema
        std::cout << "[Init] Creating Vector Index in Neo4j..." << std::endl;
        neo4j.createVectorIndex();

        // 3. Initialize Processors
        core::PdfParser parser;
        core::Chunker chunker(500, 50); // 500 words per chunk, 50 overlap

        // 4. File Iteration Loop
        if (!fs::exists(PDF_DIRECTORY)) {
            std::cerr << "ERROR: Directory '" << PDF_DIRECTORY << "' does not exist." << std::endl;
            std::cout << "Please create a folder named '" << PDF_DIRECTORY << "' and put some PDFs in it." << std::endl;
            return 1;
        }

        int totalFiles = 0;
        int totalChunks = 0;

        for (const auto& entry : fs::directory_iterator(PDF_DIRECTORY)) {
            if (entry.path().extension() == ".pdf") {
                std::string filepath = entry.path().string();
                std::string filename = entry.path().filename().string();

                std::cout << "\n[Processing] " << filename << "..." << std::endl;

                try {
                    // A. Parse
                    std::cout << "  -> Parsing pages..." << std::endl;
                    std::vector<std::string> pages = parser.parsePages(filepath);

                    // B. Chunk
                    std::cout << "  -> Chunking text..." << std::endl;
                    std::vector<core::Chunk> chunks = chunker.chunkPages(pages, filename);

                    // C. Embed & Save
                    std::cout << "  -> Embedding & Indexing " << chunks.size() << " chunks..." << std::endl;
                    for (auto& chunk : chunks) {
                        // Get Vector Embedding
                        chunk.embedding = ollama.getEmbedding(chunk.text);

                        // Save to Graph
                        neo4j.insertChunk(chunk);
                        // try {
                        //     // Use 'conceptClient' here, NOT 'embeddingClient'
                        //     std::vector<std::string> concepts = conceptClient.extractConcepts(chunk.text);
                        //     neo4j.insertConcepts(chunk.id, concepts);
                        // } catch (const std::exception& e) {
                        //     std::cerr << "   [Warning] Concept extraction failed: " << e.what() << std::endl;
                        // }
                        std::cout << "." << std::flush; // Progress indicator
                    }
                    std::cout << " Done!" << std::endl;

                    totalFiles++;
                    totalChunks += chunks.size();

                } catch (const std::exception& e) {
                    std::cerr << "  -> FAILED: " << e.what() << std::endl;
                }
            }
        }

        std::cout << "\n[Post-Processing] Linking similar chunks (Semantic Graph)..." << std::endl;
        // 0.85 is a high threshold; lowers it to 0.75 if you want more connections.
        neo4j.connectSimilarChunks(0.80);

        std::cout << "\n=== Ingestion Complete ===" << std::endl;
        std::cout << "Files Processed: " << totalFiles << std::endl;
        std::cout << "Chunks Indexed:  " << totalChunks << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "CRITICAL ERROR: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
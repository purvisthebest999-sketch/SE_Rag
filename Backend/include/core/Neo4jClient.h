//
// Created by Purv Patel on 1/6/26.
//

#ifndef SE_RAG_NEO4JCLIENT_H
#define SE_RAG_NEO4JCLIENT_H

#include "Types.h"
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace core {

    class Neo4jClient {

        struct SearchResult {
            std::string text;
            double score;
            std::string filename;
            int page_number;
            std::string id;
        };

        struct GraphData {
            nlohmann::json nodes;
            nlohmann::json links;
        };

    public:
        // Default to local Docker instance credentials
        Neo4jClient(std::string uri = "http://localhost:7474",
                    std::string user = "neo4j",
                    std::string password = "password");

        /**
         * Checks if we can connect to the database.
         */
        [[nodiscard]] bool isConnected() const;

        /**
         * Creates the Vector Index required for RAG.
         * You usually only need to run this once.
         */
        void createVectorIndex() const;

        /**
         * Inserts a Chunk node and creates a relationship to its Source Document.
         * Node: (:Chunk {id, text, page})
         * Edge: (:Chunk)-[:PART_OF]->(:Document {filename})
         */
        void insertChunk(const Chunk& chunk) const;

        /**
         * Executes a raw Cypher query (useful for testing or generic queries).
         */
        void executeCypher(const std::string& cypher, const std::string& paramJson = "{}") const;

        void connectSimilarChunks(double threshold = 0.85) const;

        /**
         * Performs a Vector Search to find the most relevant chunks.
         * @param embedding The vector embedding of the user's query.
         * @param limit Number of results to return (default 5).
         * @return A list of relevant text chunks with their similarity scores.
         */
        [[nodiscard]] std::vector<SearchResult> searchVectors(const std::vector<double>& embedding, int limit = 5) const;

        /**
         * Creates Concept nodes and links them to the Chunk.
         * Query: MERGE (c:Concept {id: ...}) MERGE (chunk)-[:MENTIONS]->(c)
         */
        void insertConcepts(const std::string& chunkId, const std::vector<std::string>& concepts) const;


        [[nodiscard]] GraphData getGraphData(int limit = 500) const;

        // Add to the class:
        [[nodiscard]] std::vector<SearchResult> getRandomChunks(int limit = 5) const;

        [[nodiscard]] nlohmann::json getNodeDetails(const std::string& id) const;

    private:
        std::string txEndpoint_; // e.g., http://localhost:7474/db/neo4j/tx/commit
        std::string authHeader_; // Base64 encoded "user:pass"
    };

}

#endif //SE_RAG_NEO4JCLIENT_H
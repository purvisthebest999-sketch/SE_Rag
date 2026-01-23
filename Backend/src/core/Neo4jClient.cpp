//
// Created by Purv Patel on 1/6/26.
//
#include "core/Neo4jClient.h"

#include "core/Neo4jClient.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>

using json = nlohmann::json;

namespace core {


    // --- Helper Function: Base64 Encoding ---
    // We implement this manually because cpr::util::base64Encode is often not exposed.
    static std::string base64_encode(const std::string &in) {
        std::string out;
        std::string b64_chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        int val = 0;
        int valb = -6;

        for (unsigned char c : in) {
            val = (val << 8) + c;
            valb += 8;
            while (valb >= 0) {
                out.push_back(b64_chars[(val >> valb) & 0x3F]);
                valb -= 6;
            }
        }

        if (valb > -6) {
            out.push_back(b64_chars[((val << 8) >> (valb + 8)) & 0x3F]);
        }

        while (out.size() % 4) {
            out.push_back('=');
        }

        return out;
    }

    Neo4jClient::Neo4jClient(std::string uri, std::string user, std::string password) {
        // Construct the Transactional HTTP Endpoint
        // If uri is "http://localhost:7474", we append the db path
        if (uri.back() == '/') uri.pop_back();
        txEndpoint_ = uri + "/db/neo4j/tx/commit";

        // Create Basic Auth Header
        authHeader_ = "Basic " + base64_encode(user + ":" + password);
    }

    bool Neo4jClient::isConnected() const {
        // Simple query to check connection: "RETURN 1"
        json body = {
            {"statements", {{ {"statement", "RETURN 1"} }}}
        };

        auto r = cpr::Post(cpr::Url{txEndpoint_},
                           cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                           cpr::Body{body.dump()});

        return r.status_code == 200;
    }

    void Neo4jClient::createVectorIndex() const {
        // Cypher to create a vector index on Chunk(embedding)
        std::string query =
            "CREATE VECTOR INDEX chunk_embeddings IF NOT EXISTS "
            "FOR (c:Chunk) ON (c.embedding) "
            "OPTIONS {indexConfig: { "
            " `vector.dimensions`: 768, "
            " `vector.similarity_function`: 'cosine' "
            "}}";

        executeCypher(query);
    }

    void Neo4jClient::insertChunk(const Chunk& chunk) const {
        // We use MERGE for the Document (so we don't duplicate it)
        // We use MERGE/CREATE for the Chunk
        // NOTE: $embedding must be passed as a parameter to handle the array correctly

        std::string query =
            "MERGE (d:Document {filename: $filename}) "
            "MERGE (c:Chunk {id: $id}) "
            "SET c.text = $text, c.page = $page, c.embedding = $embedding "
            "MERGE (c)-[:PART_OF]->(d)";

        json params = {
            {"filename", chunk.filename},
            {"id", chunk.id},
            {"text", chunk.text},
            {"page", chunk.page_number},
            {"embedding", chunk.embedding}
        };

        executeCypher(query, params.dump());
    }

    void Neo4jClient::executeCypher(const std::string& cypher, const std::string& paramJson) const {
        // Construct the Neo4j JSON Payload
        // Structure: { "statements": [ { "statement": "...", "parameters": ... } ] }
        json statement = {
            {"statement", cypher}
        };

        if (!paramJson.empty() && paramJson != "{}") {
            statement["parameters"] = json::parse(paramJson);
        }

        json body = {
            {"statements", json::array({ statement })}
        };

        auto r = cpr::Post(cpr::Url{txEndpoint_},
                           cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                           cpr::Body{body.dump()});

        if (r.status_code != 200) {
            throw std::runtime_error("Neo4j Request Failed (" + std::to_string(r.status_code) + "): " + r.text);
        }

        // Check for internal Neo4j errors (query syntax errors, etc.)
        auto jsonResp = json::parse(r.text);
        if (!jsonResp["errors"].empty()) {
            throw std::runtime_error("Neo4j Cypher Error: " + jsonResp["errors"][0]["message"].get<std::string>());
        }
    }

    void Neo4jClient::connectSimilarChunks(double threshold) const {
        // This query iterates over every Chunk, searches for its neighbors
        // using the 'chunk_embeddings' index, and creates a RELATED_TO relationship.
        std::string query =
            "MATCH (c:Chunk) "
            "WHERE c.embedding IS NOT NULL "
            "CALL db.index.vector.queryNodes('chunk_embeddings', 6, c.embedding) "
            "YIELD node AS neighbor, score "
            "WHERE neighbor.id <> c.id AND score >= $threshold "
            "MERGE (c)-[r:RELATED_TO]->(neighbor) "
            "SET r.score = score";

        json params = {
            {"threshold", threshold}
        };

        executeCypher(query, params.dump());
    }
}
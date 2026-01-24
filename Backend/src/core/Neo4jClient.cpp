//
// Created by Purv Patel on 1/6/26.
//
#include "core/Neo4jClient.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>
#include <vector>

using json = nlohmann::json;

namespace core {

    // --- Helper Function: Base64 Encoding ---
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

    // --- Class Implementation ---

    Neo4jClient::Neo4jClient(std::string uri, std::string user, std::string password) {
        if (!uri.empty() && uri.back() == '/') {
            uri.pop_back();
        }
        txEndpoint_ = uri + "/db/neo4j/tx/commit";
        authHeader_ = "Basic " + base64_encode(user + ":" + password);
    }

    bool Neo4jClient::isConnected() const {
        json body = { {"statements", {{ {"statement", "RETURN 1"} }}} };
        auto r = cpr::Post(cpr::Url{txEndpoint_},
                           cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                           cpr::Body{body.dump()});
        return r.status_code == 200;
    }

    void Neo4jClient::createVectorIndex() const {
        // Create index for 'nomic-embed-text' (768 dimensions)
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
        std::string query =
            "MERGE (d:Document {filename: $filename}) "
            "MERGE (c:Chunk {id: $id}) "
            // FIX: Added 'c.filename = $filename' below
            "SET c.text = $text, c.page = $page, c.embedding = $embedding, c.filename = $filename "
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

    void Neo4jClient::insertConcepts(const std::string& chunkId, const std::vector<std::string>& concepts) const {
        if (concepts.empty()) return;
        std::string query =
            "MATCH (ch:Chunk {id: $chunkId}) "
            "UNWIND $concepts AS conceptName "
            "MERGE (c:Concept {id: toLower(conceptName)}) "
            "ON CREATE SET c.name = conceptName "
            "MERGE (ch)-[:MENTIONS]->(c)";

        json params = {
            {"chunkId", chunkId},
            {"concepts", concepts}
        };
        executeCypher(query, params.dump());
    }

    void Neo4jClient::connectSimilarChunks(double threshold) const {
        std::string query =
            "MATCH (c:Chunk) "
            "WHERE c.embedding IS NOT NULL "
            "CALL db.index.vector.queryNodes('chunk_embeddings', 6, c.embedding) "
            "YIELD node AS neighbor, score "
            "WHERE neighbor.id <> c.id AND score >= $threshold "
            "MERGE (c)-[r:RELATED_TO]->(neighbor) "
            "SET r.score = score";

        json params = { {"threshold", threshold} };
        executeCypher(query, params.dump());
    }

    std::vector<Neo4jClient::SearchResult> Neo4jClient::searchVectors(const std::vector<double>& embedding, int limit) const {
        std::string query =
            "CALL db.index.vector.queryNodes('chunk_embeddings', $limit, $embedding) "
            "YIELD node, score "
            "RETURN node.text AS text, node.filename AS filename, score, node.page, node.id";

        json params = {
            {"limit", limit},
            {"embedding", embedding}
        };

        json body = {
            {"statements", {{
                {"statement", query},
                {"parameters", params}
            }}}
        };

        auto r = cpr::Post(cpr::Url{txEndpoint_},
                           cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                           cpr::Body{body.dump()});

        if (r.status_code != 200) {
            std::cerr << "[Error] Neo4j HTTP Error: " << r.status_code << " " << r.text << std::endl;
            return {};
        }

        // --- DEBUG PRINT: Inspect the raw JSON if something fails ---
        // std::cout << "DEBUG: Raw Neo4j Response: " << r.text << std::endl;

        std::vector<SearchResult> results;
        try {
            auto resp = json::parse(r.text);

            // 1. Check for database errors (e.g., Index Missing)
            if (resp.contains("errors") && !resp["errors"].empty()) {
                std::cerr << "[Error] Neo4j Cypher Error: " << resp["errors"][0]["message"].get<std::string>() << std::endl;
                return {};
            }

            // 2. Safely parse results
            if (resp["results"].empty() || resp["results"][0]["data"].empty()) return {};

            for (const auto& row : resp["results"][0]["data"]) {
                SearchResult res;
                // Use .value() to safely handle nulls/missing fields
                auto rowArr = row["row"];
                res.text = rowArr[0].is_string() ? rowArr[0].get<std::string>() : "[No Text]";
                res.filename = rowArr[1].is_string() ? rowArr[1].get<std::string>() : "[Unknown File]";
                res.score = rowArr[2].is_number() ? rowArr[2].get<double>() : 0.0;
                res.page_number = rowArr[3].is_number() ? rowArr[3].get<int>() : 1;
                res.id = rowArr[4].is_string() ? rowArr[4].get<std::string>() : "[null id]";
                results.push_back(res);
            }
        } catch (const std::exception& e) {
            std::cerr << "[Error] Failed to parse search results: " << e.what() << std::endl;
            std::cerr << "Response was: " << r.text << std::endl;
        }

        return results;
    }

    void Neo4jClient::executeCypher(const std::string& cypher, const std::string& paramJson) const {
        json statement = { {"statement", cypher} };
        if (!paramJson.empty() && paramJson != "{}") {
            statement["parameters"] = json::parse(paramJson);
        }
        json body = { {"statements", json::array({ statement })} };

        auto r = cpr::Post(cpr::Url{txEndpoint_},
                           cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                           cpr::Body{body.dump()});

        if (r.status_code != 200) {
            throw std::runtime_error("Neo4j Request Failed (" + std::to_string(r.status_code) + "): " + r.text);
        }
        auto jsonResp = json::parse(r.text);
        if (!jsonResp["errors"].empty()) {
            throw std::runtime_error("Neo4j Cypher Error: " + jsonResp["errors"][0]["message"].get<std::string>());
        }
    }

    Neo4jClient::GraphData Neo4jClient::getGraphData(int limit) const {
    // Fetch nodes and relationships.
    // We get Chunks, Concepts, and the links between them.
        std::string query =
            "MATCH (n)-[r]->(m) "
            "RETURN coalesce(n.id, n.filename, n.name) AS sourceId, labels(n)[0] AS sourceType, coalesce(n.name, n.filename, n.id) AS sourceName, "
            "       coalesce(m.id, m.filename, m.name) AS targetId, labels(m)[0] AS targetType, coalesce(m.name, m.filename, m.id) AS targetName, "
            "       type(r) AS relType "
            "LIMIT $limit";

    json params = { {"limit", limit} };

    // Reuse your existing request logic (or copy the body construction)
    json body = {
        {"statements", {{
            {"statement", query},
            {"parameters", params}
        }}}
    };

    auto r = cpr::Post(cpr::Url{txEndpoint_},
                       cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                       cpr::Body{body.dump()});

    GraphData data;
    data.nodes = json::array();
    data.links = json::array();

    if (r.status_code != 200) return data;

    try {
        auto resp = json::parse(r.text);
        if (resp["results"].empty() || resp["results"][0]["data"].empty()) return data;

        std::set<std::string> uniqueNodes;

        for (const auto& row : resp["results"][0]["data"]) {
            auto rowData = row["row"];
            std::string srcId = rowData[0].get<std::string>();
            std::string srcType = rowData[1].get<std::string>();
            std::string srcName = rowData[2].is_null() ? srcId : rowData[2].get<std::string>(); // chunks might not have names

            std::string tgtId = rowData[3].get<std::string>();
            std::string tgtType = rowData[4].get<std::string>();
            std::string tgtName = rowData[5].is_null() ? tgtId : rowData[5].get<std::string>();

            // Add Source Node if new
            if (uniqueNodes.find(srcId) == uniqueNodes.end()) {
                data.nodes.push_back({ {"id", srcId}, {"group", srcType}, {"name", srcName} });
                uniqueNodes.insert(srcId);
            }

            // Add Target Node if new
            if (uniqueNodes.find(tgtId) == uniqueNodes.end()) {
                data.nodes.push_back({ {"id", tgtId}, {"group", tgtType}, {"name", tgtName} });
                uniqueNodes.insert(tgtId);
            }

            // Add Link
            data.links.push_back({ {"source", srcId}, {"target", tgtId}, {"value", 1} });
        }
    } catch (...) {}

    return data;
}

    std::vector<Neo4jClient::SearchResult> Neo4jClient::getRandomChunks(int limit) const {
        // Cypher query: Match chunks, assign a random number, sort by it, and limit
        std::string query =
            "MATCH (c:Chunk) "
            "RETURN c.text AS text, c.filename AS filename, rand() as r "
            "ORDER BY r LIMIT $limit";

        json params = {
            {"limit", limit}
        };

        // Construct the request body
        json body = {
            {"statements", {{
                {"statement", query},
                {"parameters", params}
            }}}
        };

        // Send POST request to Neo4j
        auto r = cpr::Post(cpr::Url{txEndpoint_},
                           cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                           cpr::Body{body.dump()});

        if (r.status_code != 200) {
            std::cerr << "[Error] Neo4j HTTP Error in getRandomChunks: " << r.status_code << " " << r.text << std::endl;
            return {};
        }

        std::vector<SearchResult> results;
        try {
            auto resp = json::parse(r.text);

            // Check for DB errors
            if (resp.contains("errors") && !resp["errors"].empty()) {
                std::cerr << "[Error] Neo4j Random Query Error: " << resp["errors"][0]["message"].get<std::string>() << std::endl;
                return {};
            }

            // Check if we got data
            if (resp["results"].empty() || resp["results"][0]["data"].empty()) return {};

            // Parse rows
            for (const auto& row : resp["results"][0]["data"]) {
                SearchResult res;
                auto rowArr = row["row"];

                // Safely extract fields (handling potential nulls)
                res.text = rowArr[0].is_string() ? rowArr[0].get<std::string>() : "[No Text]";
                res.filename = rowArr[1].is_string() ? rowArr[1].get<std::string>() : "[Unknown File]";
                // We don't really have a "score" for random chunks, so we set it to 1.0 or the random value
                res.score = rowArr[2].is_number() ? rowArr[2].get<double>() : 0.0;

                results.push_back(res);
            }
        } catch (const std::exception& e) {
            std::cerr << "[Error] Failed to parse random chunk results: " << e.what() << std::endl;
        }

        return results;
    }

    // [Helper to fetch single node details]
    json Neo4jClient::getNodeDetails(const std::string& id) const {
        // This query finds the node, gets its properties, and finds immediate neighbors
        std::string query =
            "MATCH (n) WHERE n.id = $id "
            "OPTIONAL MATCH (n)-[r]-(m) "
            "RETURN n.id AS id, labels(n)[0] AS type, "
            "       n.text AS text, n.name AS name, n.filename AS filename, n.page AS page, "
            "       collect({id: m.id, name: coalesce(m.name, m.filename), type: labels(m)[0]}) AS neighbors";

        json params = { {"id", id} };

        // Reuse execute logic but capture return
        json body = { {"statements", {{ {"statement", query}, {"parameters", params} }}} };

        auto r = cpr::Post(cpr::Url{txEndpoint_},
                           cpr::Header{{"Authorization", authHeader_}, {"Content-Type", "application/json"}},
                           cpr::Body{body.dump()});

        if (r.status_code != 200) return {};

        try {
            auto resp = json::parse(r.text);
            if (resp["results"].empty() || resp["results"][0]["data"].empty()) return {};

            auto row = resp["results"][0]["data"][0]["row"];

            json result;
            result["id"] = row[0];
            result["type"] = row[1];
            // Text might be null (if it's a Concept node)
            result["text"] = row[2].is_null() ? "" : row[2];
            result["name"] = row[3].is_null() ? "" : row[3];
            result["filename"] = row[4].is_null() ? "" : row[4];
            result["page"] = row[5].is_number() ? row[5].get<int>() : 1;
            result["neighbors"] = row[6];
            return result;
        } catch (...) {
            return {};
        }
    }
}
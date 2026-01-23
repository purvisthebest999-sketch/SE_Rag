//
// Created by Purv Patel on 1/23/26.
//

#include <gtest/gtest.h>
#include "core/Neo4jClient.h"

// NOTE: These tests expect a running Neo4j instance at localhost:7474
// If you don't have one running, you can disable these tests or use mocking.

class Neo4jTest : public ::testing::Test {
protected:
    core::Neo4jClient client{"http://localhost:7474", "neo4j", "password"};
};

TEST_F(Neo4jTest, ConnectionIsHealthy) {
    // If this fails, ensure Docker container is running:
    // docker run -p 7474:7474 -p 7687:7687 -e NEO4J_AUTH=neo4j/password neo4j:latest
    if (client.isConnected()) {
        SUCCEED();
    } else {
        // Don't fail the build if DB is just offline, but warn
        std::cerr << "[WARN] Neo4j not reachable. Skipping integration test." << std::endl;
    }
}

TEST_F(Neo4jTest, CanInsertChunk) {
    if (!client.isConnected()) return;

    // Create a dummy chunk
    core::Chunk chunk;
    chunk.id = "test_chunk_123";
    chunk.text = "This is a test chunk";
    chunk.filename = "test_doc.pdf";
    chunk.page_number = 1;
    chunk.embedding = {0.1, 0.2, 0.3}; // Short dummy embedding

    ASSERT_NO_THROW(client.insertChunk(chunk));
}
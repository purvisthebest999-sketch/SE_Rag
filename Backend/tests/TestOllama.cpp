//
// Created by Purv Patel on 1/23/26.
//
#include <gtest/gtest.h>
#include "core/OllamaClient.h"

class OllamaTest : public ::testing::Test {
protected:
    // NOTE: These tests require a running Ollama instance!
    core::OllamaClient client{"nomic-embed-text", "http://localhost:11434"};
};

TEST_F(OllamaTest, ServerIsRunning) {
    // If this fails, make sure Ollama is installed and running (`ollama serve`)
    EXPECT_TRUE(client.isRunning());
}

TEST_F(OllamaTest, CanGenerateEmbedding) {
    std::string text = "GraphRAG is cool.";

    std::vector<double> embedding;
    ASSERT_NO_THROW(embedding = client.getEmbedding(text));

    // Embeddings usually have high dimensionality (e.g. 768)
    EXPECT_GT(embedding.size(), 0);
    EXPECT_EQ(embedding.size(), 768); // nomic-embed-text is usually 768 dims
}
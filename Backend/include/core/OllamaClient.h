//
// Created by Purv Patel on 1/6/26.
//

#ifndef SE_RAG_OLLAMACLIENT_H
#define SE_RAG_OLLAMACLIENT_H

#include <string>
#include <vector>
#include <optional>

namespace core {

    class OllamaClient {
    public:
        // Constructor: default to localhost and a standard embedding model
        explicit OllamaClient(std::string modelName = "nomic-embed-text",
                              std::string baseUrl = "http://localhost:11434");

        /**
         * Pings the Ollama server to ensure it is running.
         * @return true if connection is successful.
         */
        [[nodiscard]] bool isRunning() const;

        /**
         * Sends text to Ollama and returns the vector embedding.
         * @param text The string to embed.
         * @return A vector of doubles (the embedding).
         * @throws std::runtime_error if the request fails.
         */
        [[nodiscard]] std::vector<double> getEmbedding(const std::string& text) const;

        /**
         * Sends a prompt to Ollama's generation API (for the chat phase later).
         * @param prompt The full prompt string.
         * @return The text response from the LLM.
         */
        [[nodiscard]] std::string generateResponse(const std::string& prompt) const;


        [[nodiscard]] std::vector<std::string> extractConcepts(const std::string& text);

    private:
        std::string modelName_;
        std::string baseUrl_;
    };

}

#endif //SE_RAG_OLLAMACLIENT_H
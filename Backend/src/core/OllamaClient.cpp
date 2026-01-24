//
// Created by Purv Patel on 1/6/26.
//
#include "core/OllamaClient.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <sstream>
#include <stdexcept>

using json = nlohmann::json;

namespace core {

    OllamaClient::OllamaClient(std::string modelName, std::string baseUrl)
        : modelName_(std::move(modelName)), baseUrl_(std::move(baseUrl)) {}

    bool OllamaClient::isRunning() const {
        // Ollama usually exposes a root endpoint or /api/tags
        auto r = cpr::Get(cpr::Url{baseUrl_ + "/"});
        return r.status_code == 200;
    }

    std::vector<double> OllamaClient::getEmbedding(const std::string& text) const {
        // Construct the JSON payload
        // API Docs: https://github.com/ollama/ollama/blob/main/docs/api.md#generate-embeddings
        json body = {
            {"model", modelName_},
            {"prompt", text}
        };

        // Send POST request
        auto response = cpr::Post(
            cpr::Url{baseUrl_ + "/api/embeddings"},
            cpr::Body{body.dump()},
            cpr::Header{{"Content-Type", "application/json"}}
        );

        if (response.status_code != 200) {
            throw std::runtime_error("Ollama Embedding Failed (" + std::to_string(response.status_code) + "): " + response.text);
        }

        // Parse Response
        try {
            auto jsonResponse = json::parse(response.text);
            return jsonResponse["embedding"].get<std::vector<double>>();
        } catch (const std::exception& e) {
            throw std::runtime_error("Failed to parse Ollama JSON: " + std::string(e.what()));
        }
    }

    std::string OllamaClient::generateResponse(const std::string& prompt) const {
        json body = {
            {"model", modelName_},
            {"prompt", prompt},
            {"stream", false} // Disable streaming for simplicity in this C++ client
        };

        auto response = cpr::Post(
            cpr::Url{baseUrl_ + "/api/generate"},
            cpr::Body{body.dump()},
            cpr::Header{{"Content-Type", "application/json"}}
        );

        if (response.status_code != 200) {
            throw std::runtime_error("Ollama Generation Failed: " + response.text);
        }

        auto jsonResponse = json::parse(response.text);
        return jsonResponse["response"].get<std::string>();
    }

    std::vector<std::string> OllamaClient::extractConcepts(const std::string& text) {
        // Prompt the LLM to find concepts
        std::string prompt =
        "Task: Extract exactly 5 key terms, named entities, or proper nouns from the text below.\n"
        "Constraint: Return ONLY a comma-separated list. No definitions. No numbering. No intro text.\n"
        "Constraint: Ensure there are only FIVE items in the comma-seperated list.\n"
        "Goal: Extracting major concepts to link various lessons from different texts.\n"
        "Text: " + text + "\n"
        "Response:";

        std::string response = generateResponse(prompt);

        // Parse comma-separated string into vector
        std::vector<std::string> concepts;
        std::stringstream ss(response);
        std::string item;

        // Split by comma
        while (std::getline(ss, item, ',')) {
            // Clean up whitespace
            size_t first = item.find_first_not_of(" \t\n\r\"'."); // Also strip quotes/dots
            size_t last = item.find_last_not_of(" \t\n\r\"'.");

            if (first != std::string::npos && last != std::string::npos) {
                std::string cleanToken = item.substr(first, (last - first + 1));

                // 3. Validation Filter (The "Anti-Hallucination" Check)
                // If it has > 6 spaces, it's a sentence, not a concept. Skip it.
                long spaceCount = std::count(cleanToken.begin(), cleanToken.end(), ' ');
                if (spaceCount < 6 && cleanToken.length() < 50 && cleanToken.length() > 2) {
                    // Additional cleanup: remove "Here is..." prefixes if they slipped through
                    if (cleanToken.find("Here are") == std::string::npos) {
                        concepts.push_back(cleanToken);
                    }
                }
            }
        }

        return concepts;
    }

}
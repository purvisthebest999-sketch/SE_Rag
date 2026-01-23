//
// Created by Purv Patel on 1/6/26.
//
#include "core/OllamaClient.h"
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include <iostream>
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

}
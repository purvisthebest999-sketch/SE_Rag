//
// Created by Purv Patel on 1/23/26.
//

#include "QuizController.h"
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

void QuizController::generateQuiz(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
    try {
        // 1. Get Context (Random chunks from your uploaded Pre-Tests)
        // This ensures the new questions are based on YOUR specific material.
        auto chunks = neo4j_.getRandomChunks(3);

        std::string contextStr;
        for (const auto& chunk : chunks) {
            contextStr += chunk.text + "\n---\n";
        }

        // 2. Prompt Engineering
        // We instruct Ollama to output STRICT JSON.
        std::string prompt =
            "You are a professor creating a new exam based on the provided material.\n"
            "Material:\n" + contextStr + "\n\n"
            "Task: Create 3 multiple-choice questions similar in style and difficulty to the material above.\n"
            "Format: Return ONLY a raw JSON array. No markdown formatting. Example:\n"
            "[{\"question\": \"...\", \"options\": [\"A\", \"B\", \"C\", \"D\"], \"answer\": \"A\"}]";

        // 3. Generate
        core::OllamaClient generator("tinyllama", "http://localhost:11434");
        std::string jsonResponse = generator.generateResponse(prompt);

        // 4. Clean & Send
        // (Optional: Parsing logic to ensure valid JSON)

        auto resp = HttpResponse::newHttpResponse();
        resp->setBody(jsonResponse);
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        callback(resp);

    } catch (const std::exception& e) {
        auto resp = HttpResponse::newHttpResponse();
        resp->setStatusCode(k500InternalServerError);
        resp->setBody(e.what());
        callback(resp);
    }
}
//
// Created by Purv Patel on 1/6/26.
//
#include "ChatController.h"
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

void ChatController::chat(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
    std::cout << "\n[Chat] Received request..." << std::endl;

    try {
        // 1. Parse Request
        auto jsonBody = json::parse(req->bodyData());
        std::string userQuery = jsonBody.value("query", "");

        std::cout << "[Chat] User Query: " << userQuery << std::endl;

        if (userQuery.empty()) {
            auto resp = HttpResponse::newHttpResponse();
            resp->setStatusCode(k400BadRequest);
            resp->setBody("Missing 'query' field");
            callback(resp);
            return;
        }

        // 2. Embed Query
        std::cout << "[Chat] Step 1: Generating embedding for query..." << std::endl;
        std::vector<double> embedding = ollama_.getEmbedding(userQuery);
        std::cout << "[Chat] Embedding generated (" << embedding.size() << " dims)." << std::endl;

        // 3. Search Vector DB
        std::cout << "[Chat] Step 2: Searching Neo4j for context..." << std::endl;
        auto results = neo4j_.searchVectors(embedding, 5);
        std::cout << "[Chat] Found " << results.size() << " relevant chunks." << std::endl;

        // 4. Construct Context
        std::string contextStr;
        for (const auto& res : results) {
            contextStr += "- " + res.text + " (Source: " + res.filename + ")\n";
        }
        if (contextStr.empty()) contextStr = "No relevant documents found.";

        // 5. Generate Answer
        std::cout << "[Chat] Step 3: Sending prompt to Ollama (This may take time)..." << std::endl;

        std::string finalPrompt =
            "You are an intelligent study assistant. "
            "Use the provided context to answer the user's question clearly and in detail. "
            "Use the knowledge of the graph to connect different aspects together"
            "Format your answer in Markdown.\n"
            "- If the context has the answer, summarize it.\n"
            "- Do not just repeat the context chunks.\n"
            "- Ignore the '|' characters and page numbers in the context.\n\n"
            "Context:\n" + contextStr + "\n\n"
            "Question: " + userQuery + "\n"
            "Answer:";

        // Use a chat model. Make sure you have pulled 'tinyllama' or 'mistral' via `ollama pull tinyllama`
        core::OllamaClient chatOllama("tinyllama", "http://localhost:11434");
        std::string answer = chatOllama.generateResponse(finalPrompt);

        std::cout << "[Chat] Step 4: Response received from Ollama!" << std::endl;

        // 6. Send Response
        json responseJson = {
            {"answer", answer},
            {"context_used", results.size()}
        };

        auto resp = HttpResponse::newHttpResponse();
        resp->setBody(responseJson.dump());
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        callback(resp);

    } catch (const std::exception& e) {
        std::cerr << "[Chat] ERROR: " << e.what() << std::endl;
        auto resp = HttpResponse::newHttpResponse();
        resp->setStatusCode(k500InternalServerError);
        resp->setBody(e.what());
        callback(resp);
    }
}
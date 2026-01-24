//
// Created by Purv Patel on 1/6/26.
//
// Replace src/server/controllers/ChatController.cpp

#include "ChatController.h"
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

void ChatController::chat(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
    try {
        auto jsonBody = json::parse(req->bodyData());
        std::string userQuery = jsonBody.value("query", "");

        int limit = jsonBody.value("limit", 5);

        if (userQuery.empty()) {
            auto resp = HttpResponse::newHttpResponse();
            resp->setStatusCode(k400BadRequest);
            callback(resp);
            return;
        }

        // 1. Embed Query
        std::vector<double> embedding = ollama_.getEmbedding(userQuery);

        // 2. Search Vector DB (Fetch top 5 chunks)
        auto results = neo4j_.searchVectors(embedding, limit);

        // 3. Return Raw Results (No LLM generation)
        json responseJson = json::array();
        for (const auto& res : results) {
            responseJson.push_back({
                {"text", res.text},
                {"filename", res.filename},
                {"score", res.score},
                {"page", res.page_number},
                {"id", res.id},
            });
        }

        auto resp = HttpResponse::newHttpResponse();
        resp->setBody(responseJson.dump());
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        callback(resp);

    } catch (const std::exception& e) {
        auto resp = HttpResponse::newHttpResponse();
        resp->setStatusCode(k500InternalServerError);
        resp->setBody(e.what());
        callback(resp);
    }
}
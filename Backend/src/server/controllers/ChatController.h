//
// Created by Purv Patel on 1/23/26.
//

#ifndef GRAPHRAGCPP_CHATCONTROLLER_H
#define GRAPHRAGCPP_CHATCONTROLLER_H

#pragma once

#include <drogon/HttpController.h>
#include "core/OllamaClient.h"
#include "core/Neo4jClient.h"

using namespace drogon;

class ChatController : public drogon::HttpController<ChatController> {
public:
    METHOD_LIST_BEGIN
        // 1. Register POST (for Chat)
        ADD_METHOD_TO(ChatController::chat, "/api/chat", Post);
    // 2. Register OPTIONS (for CORS) - THIS WAS MISSING IN YOUR FILE
    ADD_METHOD_TO(ChatController::handleOptions, "/api/chat", Options);
    METHOD_LIST_END

    void chat(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback);

    // FIX: Inline implementation for OPTIONS
    void handleOptions(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
        auto resp = HttpResponse::newHttpResponse();
        // Headers are added automatically by main.cpp
        callback(resp);
    }

private:
    core::OllamaClient ollama_{"nomic-embed-text", "http://localhost:11434"};
    core::Neo4jClient neo4j_{"http://localhost:7474", "neo4j", "password"};
};

#endif //GRAPHRAGCPP_CHATCONTROLLER_H
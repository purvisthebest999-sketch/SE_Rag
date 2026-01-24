//
// Created by Purv Patel on 1/23/26.
//

#ifndef GRAPHRAGCPP_QUIZCONTROLLER_H
#define GRAPHRAGCPP_QUIZCONTROLLER_H

#pragma once
#include <drogon/HttpController.h>
#include "core/OllamaClient.h"
#include "core/Neo4jClient.h"

using namespace drogon;

class QuizController : public drogon::HttpController<QuizController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(QuizController::generateQuiz, "/api/quiz", Post);
    ADD_METHOD_TO(QuizController::handleOptions, "/api/quiz", Options);
    METHOD_LIST_END

    void generateQuiz(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback);

    void handleOptions(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback) {
        auto resp = HttpResponse::newHttpResponse();
        callback(resp);
    }

private:
    core::OllamaClient ollama_{"nomic-embed-text", "http://localhost:11434"};
    core::Neo4jClient neo4j_{"http://localhost:7474", "neo4j", "password"};
};

#endif //GRAPHRAGCPP_QUIZCONTROLLER_H
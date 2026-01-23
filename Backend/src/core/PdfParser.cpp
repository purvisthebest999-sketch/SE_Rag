//
// Created by Purv Patel on 1/6/26.
//
#include "core/PdfParser.h"
#include "poppler-document.h"
#include "poppler-page.h"
#include <poppler-rectangle.h> // Make sure this is included
#include <iostream>
#include <utf8proc.h>
#include <regex>


// TODO: Implement PDF parsing logic
std::string core::PdfParser::parseToString(const std::string &filepath) const {

    std::string result = "";

    // Attempt to open the documet
    poppler::document * doc = poppler::document::load_from_file(filepath);

    if (doc == nullptr || doc -> is_locked()) {
        throw std::runtime_error("Failed to load PDF file: " + filepath);
    }

    //Loop through all pages and gather text
    int numPages = doc->pages();
    for (int i = 0; i<numPages; i++) {
        poppler::page * cur_page = doc->create_page(i);

        result += normalize(cur_page->text().to_latin1());
    }

    return result;
}

static std::string cleanText(const std::string& input) {
    if (input.empty()) return "";

    // DEBUG: Print raw input length
    // std::cout << "DEBUG: Raw text length: " << input.length() << std::endl;

    std::regex whitespace_re(R"(\s+)");
    std::string cleaned = std::regex_replace(input, whitespace_re, " ");

    const auto strBegin = cleaned.find_first_not_of(" ");
    if (strBegin == std::string::npos) return "";

    const auto strEnd = cleaned.find_last_not_of(" ");
    const auto range = strEnd - strBegin + 1;

    std::string final_str = cleaned.substr(strBegin, range);

    // DEBUG: Print final cleaned text
    // std::cout << "DEBUG: Cleaned text: [" << final_str << "]" << std::endl;

    return final_str;
}

std::vector<std::string> core::PdfParser::parsePages(const std::string &filepath) const {
    std::vector<std::string> result = {};

    // Attempt to open the documet
    poppler::document * doc = poppler::document::load_from_file(filepath);

    if (doc == nullptr || doc -> is_locked()) {
        throw std::runtime_error("Failed to load PDF file: " + filepath);
    }

    //Loop through all pages and gather text
    int numPages = doc->pages();
    for (int i = 0; i<numPages; i++) {
        poppler::page * cur_page = doc->create_page(i);

        // TRY DIFFERENT EXTRACTION MODES
        // converting to utf8 is standard, but let's see what we get.
        poppler::byte_array data = cur_page->text(poppler::rectf(), poppler::page::physical_layout).to_utf8();
        std::string raw_text(data.begin(), data.end());

        // DEBUGGING OUTPUT
        // std::cout << "--------------------------------------------------" << std::endl;
        // std::cout << "DEBUG: Page " << i + 1 << " Raw Extraction:" << std::endl;
        // std::cout << "'" << raw_text << "'" << std::endl;
        // std::cout << "--------------------------------------------------" << std::endl;

        result.push_back(cleanText(raw_text));
        delete cur_page;

        // result.push_back(normalize(cur_page->text().to_latin1()));
    }


    return result;

}



std::string core::PdfParser::normalize(const std::string& text) {
    utf8proc_uint8_t *result;
    const auto opt = static_cast<utf8proc_option_t>(UTF8PROC_NULLTERM | UTF8PROC_STABLE | UTF8PROC_COMPOSE | UTF8PROC_COMPAT | UTF8PROC_CASEFOLD);

    utf8proc_map((utf8proc_uint8_t*)text.c_str(), 0, &result, opt);

    std::string output(reinterpret_cast<char *>(result));
    free(result);

    std::regex whitespace_re(R"(\s+)");
    std::string cleaned = std::regex_replace(output, whitespace_re, " ");

    // 2. Trim leading/trailing whitespace
    const auto strBegin = cleaned.find_first_not_of(" ");
    if (strBegin == std::string::npos) return ""; // All spaces

    const auto strEnd = cleaned.find_last_not_of(" ");
    const auto range = strEnd - strBegin + 1;

    return cleaned.substr(strBegin, range);
}

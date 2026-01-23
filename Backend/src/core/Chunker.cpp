//
// Created by Purv Patel on 1/23/26.
//

#include "core/Chunker.h"
#include <sstream>
#include <iostream>

namespace core {

    Chunker::Chunker(int windowSize, int overlap)
        : windowSize_(windowSize), overlap_(overlap) {}

    std::vector<Chunk> Chunker::chunkText(const std::string& text, int pageNum, const std::string& filename) const {
        std::vector<Chunk> chunks;
        std::vector<std::string> words;
        std::stringstream ss(text);
        std::string word;

        // 1. Split text into words
        while (ss >> word) {
            words.push_back(word);
        }

        if (words.empty()) return chunks;

        // 2. Sliding Window
        size_t step = (windowSize_ > overlap_) ? (windowSize_ - overlap_) : windowSize_;

        for (size_t i = 0; i < words.size(); i += step) {
            std::string chunkText;
            // Collect words for this window
            for (size_t j = i; j < i + windowSize_ && j < words.size(); ++j) {
                chunkText += words[j] + " ";
            }

            if (!chunkText.empty()) {
                // Remove trailing space
                chunkText.pop_back();

                // Create Chunk object
                Chunk chunk;
                chunk.text = chunkText;
                chunk.page_number = pageNum;
                chunk.filename = filename;
                // Generate a simple ID (in production, use SHA256)
                chunk.id = filename + "_p" + std::to_string(pageNum) + "_" + std::to_string(i);

                chunks.push_back(chunk);
            }
        }

        return chunks;
    }

    std::vector<Chunk> Chunker::chunkPages(const std::vector<std::string>& pages, const std::string& filename) const {
        std::vector<Chunk> allChunks;

        // Simple strategy: Chunk each page individually.
        // Advanced strategy: Join all pages and track page numbers map (more complex).
        // For this assignment, chunking per page is usually sufficient.

        for (int i = 0; i < pages.size(); ++i) {
            std::vector<Chunk> pageChunks = chunkText(pages[i], i + 1, filename);
            allChunks.insert(allChunks.end(), pageChunks.begin(), pageChunks.end());
        }

        return allChunks;
    }

}
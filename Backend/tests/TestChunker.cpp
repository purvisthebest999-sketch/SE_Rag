//
// Created by Purv Patel on 1/23/26.
//
#include <gtest/gtest.h>
#include "core/Chunker.h"

TEST(ChunkerTest, SplitsTextIntoCorrectWindows) {
    core::Chunker chunker(10, 2); // Window 10 words, Overlap 2

    // Create a string with 20 words: "word0 word1 ... word19"
    std::string text;
    for(int i=0; i<20; ++i) text += "word" + std::to_string(i) + " ";

    std::vector<core::Chunk> chunks = chunker.chunkText(text, 1, "doc.pdf");

    // Window 10, Overlap 2, Step 8.
    // Chunk 1: 0-9
    // Chunk 2: 8-17 (Starts at 8 because of overlap)
    // Chunk 3: 16-19
    ASSERT_EQ(chunks.size(), 3);

    EXPECT_EQ(chunks[0].page_number, 1);
    EXPECT_NE(chunks[1].text.find("word8"), std::string::npos); // Overlap check
}
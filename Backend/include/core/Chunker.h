//
// Created by Purv Patel on 1/23/26.
//

#ifndef GRAPHRAGCPP_CHUNKER_H
#define GRAPHRAGCPP_CHUNKER_H

#include "Types.h"
#include <vector>
#include <string>

namespace core {

    class Chunker {
    public:
        Chunker(int windowSize = 500, int overlap = 50);

        /**
         * Splits a single large string into overlapping chunks.
         */
        [[nodiscard]] std::vector<Chunk> chunkText(
            const std::string& text,
            int pageNum,
            const std::string& filename
        ) const;

        /**
         * Convenience: Takes page-by-page text from PdfParser and chunks it.
         * Handles the case where a chunk might span across Page 1 and Page 2.
         */
        [[nodiscard]] std::vector<Chunk> chunkPages(
            const std::vector<std::string>& pages,
            const std::string& filename
        ) const;

    private:
        int windowSize_;
        int overlap_;
    };

}

#endif //GRAPHRAGCPP_CHUNKER_H
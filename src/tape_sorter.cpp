#include "tape_sorter.h"
#include "file_tape.h"

#include <algorithm>
#include <memory>
#include <queue>
#include <vector>
#include <string>
#include <filesystem>
#include <iostream>

TapeSorter::TapeSorter(size_t memoryLimitBytes,
                       const std::string& tmpDir,
                       const TapeConfig& cfg)
    : memLimit_(memoryLimitBytes), tmpDir_(tmpDir), cfg_(cfg)
{
    std::filesystem::create_directories(tmpDir_);
}

void TapeSorter::sort(ITape& input, ITape& output) {
    const size_t N = input.size();
    if (N == 0) return;

    size_t chunkSize = memLimit_ / sizeof(int32_t);
    if (chunkSize == 0) chunkSize = 1;

    std::vector<std::unique_ptr<FileTape>> runs;
    input.rewind();
    size_t remaining = N;

    while (remaining > 0) {
        size_t toRead = std::min(chunkSize, remaining);
        std::vector<int32_t> buf(toRead);

        for (size_t i = 0; i < toRead; ++i) {
            buf[i] = input.read();
            if (i + 1 < toRead) input.moveForward();
        }
        if (remaining > toRead) input.moveForward();
        remaining -= toRead;

        std::sort(buf.begin(), buf.end());

        std::string path = tmpDir_ + "/run_" + std::to_string(runs.size())
                           + ".tape";
        auto tape = std::make_unique<FileTape>(path, cfg_, toRead);
        for (size_t i = 0; i < toRead; ++i) {
            tape->write(buf[i]);
            if (i + 1 < toRead) tape->moveForward();
        }
        tape->rewind();
        runs.push_back(std::move(tape));
    }

    std::cerr << "[sort] Phase 1 complete: " << runs.size()
              << " sorted run(s).\n";

    size_t maxK = memLimit_ / sizeof(int32_t);
    if (maxK < 2) maxK = 2;

    int pass = 0;
    while (runs.size() > 1) {
        std::vector<std::unique_ptr<FileTape>> next;

        for (size_t i = 0; i < runs.size(); i += maxK) {
            size_t end  = std::min(i + maxK, runs.size());
            size_t nMerge = end - i;

            if (nMerge == 1) {
                next.push_back(std::move(runs[i]));
                continue;
            }

            size_t total = 0;
            for (size_t j = i; j < end; ++j) total += runs[j]->size();

            std::string path = tmpDir_ + "/merge_p" + std::to_string(pass)
                               + "_" + std::to_string(next.size()) + ".tape";
            auto out = std::make_unique<FileTape>(path, cfg_, total);

            using Elem = std::pair<int32_t, size_t>;
            auto cmp = [](const Elem& a, const Elem& b) {
                return a.first > b.first;
            };
            std::priority_queue<Elem, std::vector<Elem>, decltype(cmp)> pq(cmp);

            std::vector<size_t> rem(nMerge);
            for (size_t j = 0; j < nMerge; ++j) {
                runs[i + j]->rewind();
                rem[j] = runs[i + j]->size();
                if (rem[j] > 0) {
                    pq.emplace(runs[i + j]->read(), j);
                    --rem[j];
                }
            }

            bool first = true;
            while (!pq.empty()) {
                auto [val, idx] = pq.top();
                pq.pop();

                if (!first) out->moveForward();
                out->write(val);
                first = false;

                if (rem[idx] > 0) {
                    runs[i + idx]->moveForward();
                    pq.emplace(runs[i + idx]->read(), idx);
                    --rem[idx];
                }
            }

            out->rewind();
            next.push_back(std::move(out));
        }

        runs = std::move(next);
        ++pass;
        std::cerr << "[sort] Merge pass " << pass
                  << " complete: " << runs.size() << " run(s).\n";
    }

    output.rewind();
    runs[0]->rewind();
    for (size_t i = 0; i < N; ++i) {
        output.write(runs[0]->read());
        if (i + 1 < N) {
            output.moveForward();
            runs[0]->moveForward();
        }
    }

    runs.clear();
    namespace fs = std::filesystem;
    for (auto& entry : fs::directory_iterator(tmpDir_)) {
        if (entry.path().extension() == ".tape") {
            std::error_code ec;
            fs::remove(entry.path(), ec);
        }
    }

    std::cerr << "[sort] Done. " << N << " elements sorted.\n";
}
